#include "packagemanager.h"

#include <utils/http.h>
#include <utils/json.h>
#include <utils/db.h>

#include <pm/steps/packagefetchstep.h>
#include <pm/steps/packageinstallstep.h>

#include <QEloquent/transactionguard.h>

#ifdef Q_OS_WIN
#   include <windows.h>
#endif

#include <QDir>
#include <QFile>
#include <QQueue>

using namespace QEloquent;

PackageManager::PackageManager(Command *command, QObject *parent)
    : QObject{parent}
    , console(command->console)
    , command(command)
{
    auto setupDir = [this](const QString &dir, QString &var, bool internal) {
        if (internal)
            var = rootPath() + '/' + dir;
        else
            var = dir;

        QDir d(var);
        if (!d.exists(".") && !d.mkpath("."))
            return false;

        return true;
    };

    setupDir("prefixes", m_packagesPrefixDir, true);
    setupDir("packages", m_packagesOutputDir, true);
    setupDir(QDir::tempPath() + "/cspm/packages", m_packagesTempDir, false);
}

QUrl PackageManager::registryUrl() const
{
    // Checks CSPM_REGISTRY_URL in the environment; falls back to the hardcoded CDN if empty
    QString customUrl = qEnvironmentVariable("CSPM_REGISTRY_URL");
    if (!customUrl.isEmpty()) {
        return QUrl(customUrl);
    }

#ifdef CSPM_REGISTRY_URL
    return QUrl(CSPM_REGISTRY_URL);
#else
    return QUrl("https://cdn.jsdelivr.net/gh/commander15/commander-registry@main/public/v2");
#endif
}

QString PackageManager::rootPath()
{
#ifdef CSPM_DEV
    QDir dir(QDir::currentPath() + "/.cspm");
#else
    QDir dir(QDir::homePath() + "/.cspm");
#endif

    if (!dir.exists() && !dir.mkpath("."))
        return QString();
    return dir.absolutePath();
}

bool PackageManager::updatePackages()
{
    const QJsonObject index = fetchJson("/index", ":/pm/json/schemas/registry_index_v2.json");
    if (index.isEmpty())
        return false;

    auto p = Package::find(1);
    if (p) {
        console.out << p->toYaml() << Qt::endl;
    }

    QString message;
    if (!JSON::validate((":/pm/json/schemas/registry_index.json"), response.data, &message)) {
        console.err << message << Qt::endl;
        return false;
    }

    JSONError error;
    QJsonObject index = JSON::parse(response.data, &error).toObject();
    if (error.isValid()) {
        console.err << error.errorString() << Qt::endl;
        return false;
    }

    const QJsonObject packages = index.value("packages").toObject();
    QStringList packageNames = packages.keys();
    packageNames.sort();
    for (const QString &packageName : std::as_const(packageNames)) {
        const QJsonObject packageObject = packages.value(packageName).toObject();

        Package package = Package::where("name", packageName).firstOr(Package::make(packageObject));

        auto upToDate = [&package, &packageObject](const QString &field, const QDateTime &time) {
            if (!package.exists()) return false;
            return compareTimestamps(packageObject.value(field), time) >= 0;
        };

        // We skip if we are already up to date
        if (upToDate("created_at", package.createdAt()))
            continue;
        if (upToDate("updated_at", package.createdAt()) || upToDate("updated_at", package.updatedAt()))
            continue;

        updatables.append(packageName);
    }

    if (updatables.isEmpty())
        return true;

    QStringList errored;
    for (const QString &packageName : std::as_const(updatables))
        if (!updatePackage(packageName))
            errored.append(packageName);

    return errored.isEmpty();
}

bool PackageManager::updatePackage(const QString &name)
{
    const QJsonObject manifest = fetchJson("/packages/" + name + "/manifest");
    if (manifest.isEmpty())
        return false;

    Package package = Package::where("name", name).firstOr(Package::make(manifest));
    if (!package.save()) {
        console.err << package.lastError().text() << Qt::endl;
        return false;
    }

    const QJsonObject versions = manifest.value("versions").toObject();
    QStringList versionStrings = versions.keys();
    versionStrings.sort();

    for (const QString &versionStr : std::as_const(versionStrings)) {
        const QJsonObject versionManifest = versions.value(versionStr).toObject();
        if (versionManifest.isEmpty())
            continue;

        auto makeVersion = [&package, &versionManifest]() {
            PackageVersion v = PackageVersion::make({ {"package_id", package.id()} });
            v.fill(versionManifest);
            return v;
        };

        PackageVersion version = PackageVersion::where("package_id", package.id())
                                     .andWhere("version", versionStr)
                                     .firstOr(makeVersion());

        auto upToDate = [&versionManifest](const QString &field, const QDateTime &time) {
            return compareTimestamps(versionManifest.value(field), time) >= 0;
        };

        if (upToDate("created_at", version.createdAt()))
            continue;

        if (upToDate("updated_at", version.createdAt()) || upToDate("updated_at", version.updatedAt()))
            continue;

        TransactionGuard guard;

        version.manifest = versionManifest;
        if (!version.save()) {
            continue;
        }

        const QJsonObject dependencies = versionManifest.value("dependencies").toObject();
        const QStringList depNames = dependencies.keys();
        for(const QString &depName : std::as_const(depNames)) {
            const QJsonValue value = dependencies.value(depName);

            PackageDependency dep = PackageDependency::where("version_id", version.id())
                                               .andWhere("name", depName)
                                               .firstOr(PackageDependency::make());

            dep.name = { {"default", depName} };
            dep.type = PackageDependency::CspmDependency;

            // Version only
            if (value.isString()) {
                dep.version = value.toString();
            }

            if (!dep.save()) {
                return false;
            }
        }

        if (!guard.commit()) {
            return false;
        }
    }

    return true;
}

Collection<Package> PackageManager::search(const QString &query, const SearchOptions &options) const
{
    return buildSearch(query, options).paginateOr(Collection<Package>(), 1, 100);
}

QueryBuilder<Package> PackageManager::buildSearch(const QString &query, const SearchOptions &options) const
{
    auto q = Package::with("versions");

    switch (options.match) {
    case SearchOptions::ExactMatch:
        q.where("name", query);
        break;

    case SearchOptions::RelativeMatch:
        q.where("name", "LIKE", query + "%");
        break;

    case SearchOptions::PartialMatch:
        q.where("name", "%" + query + "%");
        break;
    }

    return q;
}

Package PackageManager::get(const QString &packageName) const
{
    if (!packageName.contains('@'))
        return get(packageName, QString());

    const QString name = packageName.section('@', 0, 0);
    const QString version = packageName.section('@', -1, -1);
    return get(name, version);
}

Package PackageManager::get(const QString &packageName, const QString &versionFilter) const
{
    auto query = Package::where("name", packageName);

    if (versionFilter.isEmpty())
        return query.firstOr(Package());

    auto p = query.first();
    if (!p)
        return Package();

    auto q2 = p->versions();

    QString op;
    Version v = parseVersionFilter(versionFilter, &op);

    if (op.isEmpty()) {
        if (v.str.isEmpty())
            return p.value();
        else
            q2.where("version_str", v.str);
    }

    auto filter = [&q2, &op](const QString &field, int value) {
        if (value >= 0)
            q2.where(field, op, value);
    };

    filter("version_major", v.major);
    filter("version_minor", v.minor);
    filter("version_patch", v.patch);
    filter("version_build", v.build);

    p->load("versions");
    return p.value();
}

QStringList PackageManager::prepareInstall(const QStringList &packageNames) const
{
    return packageNames;
}

int PackageManager::install(const QString &packageName, const InstallOptions &options)
{
    auto match = get(packageName);

    if (match.id() <= 0) {
        console.err << "package " << packageName << " not found" << Qt::endl;
        return -1;
    }

    // Install latest version
    auto version = PackageVersion::where("package_id", match.id())
                       .whereRaw("MAX(version_str)")
                       .first();

    if (!version) {
        return -1;
    }

    return install(match, version.value(), options);
}

int PackageManager::install(const QString &packageName, const QString &version, const InstallOptions &options)
{
    return -1;
}

int PackageManager::install(const Package &package, const PackageVersion &version, const InstallOptions &options)
{
    const QString relativePath = package.name() + '/' + version.version.str;
    const QString tempDir = m_packagesTempDir + '/' + relativePath;

    PackageContext context = {
        .package = package,
        .version = version,
        .sourceDir = tempDir + "/source",
        .buildDir = tempDir + "/build",
        .installDir = packageInstallPrefix(package, version),
        .packageDir = packageOutputDir(package),
        .dev = options.dev,
        .cache = options.cache,
        .lowBandwidth = options.lowBandwidth
    };

    for (const PackageDependency &dep : version.dependencies()) {
        int result = 0;

        if (dep.version.isEmpty()) {
            result = PackageManager::install(dep.name, options);
        } else {
        }

        if (result != 0) return result;
    }

    PackageInstallStep install(this, command);
    return PackageStep::runOne("Installing " + package.name() + '@' + version.version.str, context, &install, console).exitCode();
}

QString PackageManager::packageInstallPrefix(const Package &package, const PackageVersion &version) const
{
    return m_packagesPrefixDir + '/' + package.name() + '/' + version.version.str;
}

QString PackageManager::packageOutputDir(const Package &package) const
{
    return m_packagesOutputDir + '/' + package.name() + "/packages";
}

QString PackageManager::getCMakeUserRegistryPath(const Package &package) const
{
#ifdef Q_OS_LINUX
    return QDir::homePath() + "/.cmake/packages/" + package.cmakeName();
#else
    return QStringLiteral("Software\\Kitware\\CMake\\Packages\\") + package.cmakeName();
#endif
}

void PackageManager::registerWithCMakeUserRegistry(const Package &package, const PackageVersion &version)
{
    const QString versionEntry = version.version.str + "_cspm";

#ifdef Q_OS_LINUX
    // 1. Get the CMake registry path for this package
    QString registryPath = getCMakeUserRegistryPath(package);

    QDir dir(registryPath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    // 2. The install prefix path for this specific version
    QString installPrefix = packageInstallPrefix(package, version);

    // 3. Write the tracking file
    QString filePath = registryPath + '/' + versionEntry;
    QFile file(filePath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << installPrefix << "\n";
        file.close();
    }
#elif defined(Q_OS_WIN)
    // 1. Convert Qt strings cleanly to Windows native wide strings (std::wstring)
    std::wstring subKey = getCMakeUserRegistryPath(package).toStdWString();
    std::wstring entryName = versionEntry.toStdWString();
    std::wstring installPrefix = packageInstallPrefix(package, version).toStdWString();

    HKEY hKey;
    DWORD disposition;

    // 2. Create or open the registry key
    LONG result = RegCreateKeyExW(
        HKEY_CURRENT_USER,       // Hive (User Package Registry is always HKCU)
        subKey.c_str(),          // Subkey path (Software\Kitware\CMake\Packages\<PackageName>)
        0,                       // Reserved
        NULL,                    // Class type (optional)
        REG_OPTION_NON_VOLATILE, // Persists after reboots
        KEY_SET_VALUE,           // Required security access mask
        NULL,                    // Security attributes
        &hKey,                   // Pointer to the opened key handle
        &disposition             // Returns whether key was opened or created
        );

    if (result != ERROR_SUCCESS) {
        return; // Function is void, just return
    }

    // 3. Set the value using byte size calculation
    DWORD dataSizeInBytes = static_cast<DWORD>((installPrefix.length() + 1) * sizeof(wchar_t));

    result = RegSetValueExW(
        hKey,
        entryName.c_str(),       // The version string serves as the unique entry name
        0,                       // Reserved
        REG_SZ,                  // Data type (Null-terminated string)
        reinterpret_cast<const BYTE*>(installPrefix.c_str()),
        dataSizeInBytes
        );

    // 4. Always close handles
    RegCloseKey(hKey);
#endif
}

void PackageManager::unregisterWithCMakeUserRegistry(const Package &package, const PackageVersion &version)
{
    const QString versionEntry = version.version.str + "_cspm";

#ifdef Q_OS_LINUX
    // 1. Get the CMake registry path for this package
    QString registryPath = getCMakeUserRegistryPath(package);
    QString filePath = registryPath + '/' + versionEntry;

    QFile file(filePath);
    if (file.exists()) {
        QString installPrefix = packageInstallPrefix(package, version);

        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&file);
            QString storedPath = in.readLine().trimmed();
            file.close();

            if (storedPath == installPrefix) {
                file.remove();
            }
        }
    }

    // 2. Clean up the registry folder if empty
    QDir dir(registryPath);
    if (dir.exists() && dir.entryList(QDir::NoDotAndDotDot | QDir::Files | QDir::Dirs).isEmpty()) {
        dir.rmdir(".");
    }
#elif defined(Q_OS_WIN)
    std::wstring subKey = getCMakeUserRegistryPath(package).toStdWString();
    std::wstring entryName = versionEntry.toStdWString();

    HKEY hKey;
    // Open the key with write and query permissions (needed to inspect if it's empty later)
    LONG result = RegOpenKeyExW(
        HKEY_CURRENT_USER,
        subKey.c_str(),
        0,
        KEY_SET_VALUE | KEY_QUERY_VALUE,
        &hKey
        );

    if (result != ERROR_SUCCESS) {
        // If the key doesn't exist, there is nothing to unregister
        return;
    }

    // 1. Delete the specific version value
    RegDeleteValueW(hKey, entryName.c_str());

    // 2. Query the key to see if any values or subkeys remain
    DWORD cSubKeys = 0;
    DWORD cValues = 0;
    result = RegQueryInfoKeyW(
        hKey,                  // Key handle
        NULL, NULL, NULL,      // Class info out parameters
        &cSubKeys,             // Number of subkeys
        NULL, NULL,            // Max subkey sizes
        &cValues,              // Number of values remaining under this key
        NULL, NULL, NULL, NULL // Max value sizes & security descriptor
        );

    // Close the key handle before attempting a parental deletion
    RegCloseKey(hKey);

    // 3. Clean up the parent Registry Key if no values or subkeys remain
    if (result == ERROR_SUCCESS && cSubKeys == 0 && cValues == 0) {
        RegDeleteKeyW(HKEY_CURRENT_USER, subKey.c_str());
    }
#endif
}

Version PackageManager::parseVersionFilter(const QString &str, QString *oper)
{
    // 1. Clean and trim the filter string
    QString cleanedFilter = str.trimmed();
    if (cleanedFilter.isEmpty()) {
        return Version(); // No filter means nothing to do
    }

    // 2. Parse operator and target version from the filter
    QString op = "=";
    QString targetStr = cleanedFilter;

    if (cleanedFilter.startsWith(">=")) {
        op = ">=";
        targetStr = cleanedFilter.mid(2).trimmed();
    } else if (cleanedFilter.startsWith("<=")) {
        op = "<=";
        targetStr = cleanedFilter.mid(2).trimmed();
    } else if (cleanedFilter.startsWith(">")) {
        op = ">";
        targetStr = cleanedFilter.mid(1).trimmed();
    } else if (cleanedFilter.startsWith("<")) {
        op = "<";
        targetStr = cleanedFilter.mid(1).trimmed();
    } else if (cleanedFilter.startsWith("=")) {
        op = "=";
        targetStr = cleanedFilter.mid(1).trimmed();
    }

    // 3. Helper lambda to strip leading 'v'/'V' and parse into numeric components
    auto parseVersionParts = [](const QString &vStr) -> QVector<int> {
        QString s = vStr.trimmed();
        if (s.startsWith('v') || s.startsWith('V')) {
            s.remove(0, 1);
        }

        const QStringList parts = s.split('.');
        QVector<int> numericParts;
        numericParts.reserve(parts.size());
        for (const QString &part : parts) {
            bool ok = false;
            int val = part.toInt(&ok);
            numericParts.append(ok ? val : 0);
        }
        return numericParts;
    };

    const QVector<int> parts = parseVersionParts(targetStr);
    Version v = { .str = str };
    auto setPart = [&v, &parts](int index, int &val) {
        if (index < parts.size())
            val = parts.at(index);
    };

    setPart(0, v.major);
    setPart(1, v.minor);
    setPart(2, v.patch);
    setPart(3, v.build);

    if (oper != nullptr)
        *oper = op;

    return v;
}

bool PackageManager::versionMatch(const QString &version, const QString &filter)
{
    // 1. Clean and trim the filter string
    QString cleanedFilter = filter.trimmed();
    if (cleanedFilter.isEmpty()) {
        return true; // No filter means everything matches
    }

    // 2. Parse operator and target version from the filter
    QString op = "=";
    QString targetStr = cleanedFilter;

    if (cleanedFilter.startsWith(">=")) {
        op = ">=";
        targetStr = cleanedFilter.mid(2).trimmed();
    } else if (cleanedFilter.startsWith("<=")) {
        op = "<=";
        targetStr = cleanedFilter.mid(2).trimmed();
    } else if (cleanedFilter.startsWith(">")) {
        op = ">";
        targetStr = cleanedFilter.mid(1).trimmed();
    } else if (cleanedFilter.startsWith("<")) {
        op = "<";
        targetStr = cleanedFilter.mid(1).trimmed();
    } else if (cleanedFilter.startsWith("=")) {
        op = "=";
        targetStr = cleanedFilter.mid(1).trimmed();
    }

    // 3. Helper lambda to strip leading 'v'/'V' and parse into numeric components
    auto parseVersionParts = [](const QString &vStr) -> QVector<int> {
        QString s = vStr.trimmed();
        if (s.startsWith('v') || s.startsWith('V')) {
            s.remove(0, 1);
        }

        const QStringList parts = s.split('.');
        QVector<int> numericParts;
        numericParts.reserve(parts.size());
        for (const QString &part : parts) {
            bool ok = false;
            int val = part.toInt(&ok);
            numericParts.append(ok ? val : 0);
        }
        return numericParts;
    };

    QVector<int> v1Parts = parseVersionParts(version);
    QVector<int> v2Parts = parseVersionParts(targetStr);

    // 4. Compare version parts with zero-padding for differing lengths (e.g., "1.0" vs "1.0.0")
    int maxLen = qMax(v1Parts.size(), v2Parts.size());
    int cmp = 0;

    for (int i = 0; i < maxLen; ++i) {
        int n1 = i < v1Parts.size() ? v1Parts[i] : 0;
        int n2 = i < v2Parts.size() ? v2Parts[i] : 0;

        if (n1 < n2) {
            cmp = -1;
            break;
        } else if (n1 > n2) {
            cmp = 1;
            break;
        }
    }

    // 5. Evaluate based on the operator
    if (op == ">=") return (cmp >= 0);
    if (op == "<=") return (cmp <= 0);
    if (op == ">")  return (cmp > 0);
    if (op == "<")  return (cmp < 0);
    if (op == "=")  return (cmp == 0);

    return false;
}

QUrl PackageManager::url(const QString &path) const
{
    QUrl url = registryUrl();
    url.setPath(url.path() + path);
    return url;
}

QJsonObject PackageManager::fetchJson(const QString &path)
{
    return fetchJson(path, QString());
}

QJsonObject PackageManager::fetchJson(const QString &path, const QString &schema)
{
    QJsonParseError parseError;
    HttpResponse httpResponse;
    QJsonObject json = fetchJson(path, &parseError, &httpResponse);

    if (!httpResponse.success()) {
        console.err << httpResponse.errorString << Qt::endl;
        return QJsonObject();
    }

    if (parseError.error != QJsonParseError::NoError) {
        console.err << parseError.errorString() << Qt::endl;
        return QJsonObject();
    }

    if (!schema.isEmpty()) {
        QString validationMessage;
        if (!JSON::validate(schema, httpResponse.data, &validationMessage)) {
            console.err << validationMessage << Qt::endl;
            return QJsonObject();
        }
    }

    return json;
}

QJsonObject PackageManager::fetchJson(const QString &path, QJsonParseError *parseError, HttpResponse *response)
{
    const QUrl url = this->url(path + ".json");
    const HttpResponse res = HTTP::get(url);

    if (response != nullptr)
        *response = res;

    if (!res.success()) {
        console.err << res.errorString << Qt::endl;
        return QJsonObject();
    }

    const QJsonDocument doc = QJsonDocument::fromJson(res.data, parseError);

    if (parseError != nullptr && parseError->error != QJsonParseError::NoError) {
        console.err << parseError->errorString() << Qt::endl;
        return QJsonObject();
    }

    return doc.object();
}

int PackageManager::compareTimestamps(const QJsonValue &timestamp, const QDateTime &time)
{
    return compareTimestamps(timestamp.toString(), time);
}

int PackageManager::compareTimestamps(const QString &timestamp, const QDateTime &time)
{
    QDateTime t1 = QDateTime::fromString(timestamp, Qt::ISODate);
    t1.setTimeZone(QTimeZone::utc());

    QDateTime t2 = time.toUTC();;

    if (t1 < t2)
        return -1;
    else if (t1 > t2)
        return 1;
    else
        return 0;
}

int PackageManager::compareTimestamps(const QString &timestamp1, const QString &timestamp2)
{
    QDateTime t1 = QDateTime::fromString(timestamp1, Qt::ISODate);
    t1.setTimeZone(QTimeZone::utc());

    QDateTime t2 = QDateTime::fromString(timestamp2);
    t2.setTimeZone(QTimeZone::utc());

    if (t1 < t2)
        return -1;
    else if (t1 > t2)
        return 1;
    else
        return 0;
}