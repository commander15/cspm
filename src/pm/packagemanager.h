#ifndef PACKAGEMANAGER_H
#define PACKAGEMANAGER_H

#include <core/command.h>
#include <pm/steps/packagestep.h>

#include <QObject>
#include <QJsonObject>

class Package;
class PackageVersion;
class PackageManagerSettings;

class PackageManager : public QObject
{
    Q_OBJECT

public:
    struct SearchOptions {
        enum MatchType { ExactMatch, RelativeMatch, PartialMatch };
        MatchType match = RelativeMatch;
    };

    struct InstallOptions {
        bool dev = false;
        bool cache = true;
        bool lowBandwidth = false;
    };

    explicit PackageManager(Command *command, QObject *parent = nullptr);

    QUrl registryUrl() const;
    static QString rootPath();

    bool updatePackages();
    bool updatePackage(const QString &name);

    Collection<Package> search(const QString &query, const SearchOptions &options) const;
    QueryBuilder<Package> buildSearch(const QString &query, const SearchOptions &options) const;

    Package get(const QString &packageName) const;
    Package get(const QString &packageName, const QString &versionFilter) const;

    QStringList prepareInstall(const QStringList &packageNames) const;

    int install(const QString &packageName, const InstallOptions &options);
    int install(const QString &packageName, const QString &version, const InstallOptions &options);
    int install(const Package &package, const PackageVersion &version, const InstallOptions &options);

    QString packageSourceDir(const Package &package, const PackageVersion &version) const;
    QString packageInstallPrefix(const Package &package, const PackageVersion &version) const;
    QString packageOutputDir(const Package &package) const;

    QString getCMakeUserRegistryPath(const Package &package) const;
    void registerWithCMakeUserRegistry(const Package &package, const PackageVersion &version);
    void unregisterWithCMakeUserRegistry(const Package &package, const PackageVersion &version);

    static Version parseVersionFilter(const QString &str, QString *oper = nullptr);
    static bool versionMatch(const QString &version, const QString &filter);

private:
    QUrl url(const QString &path) const;
    QJsonObject fetchJson(const QString &path);
    QJsonObject fetchJson(const QString &path, const QString &schema);
    QJsonObject fetchJson(const QString &path, QJsonParseError *parseError, struct HttpResponse *response = nullptr);

    static int compareTimestamps(const QJsonValue &timestamp, const QDateTime &time);
    static int compareTimestamps(const QString &timestamp, const QDateTime &time);
    static int compareTimestamps(const QString &timestamp1, const QString &timestamp2);

    QList<Package> getPackages(const QString &filters) const;
    QList<PackageVersion> getPackageVersions(const QString &filters) const;

    ConsoleStreams console;
    Command *command;

    QString m_packagesPrefixDir;
    QString m_packagesOutputDir;
    QString m_packagesTempDir;
};


class PackageManagerSettings
{
public:
};

#endif // PACKAGEMANAGER_H
