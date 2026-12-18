#include "package.h"

#include <QJsonObject>

int PackageVersion::getVersionPart(int index) const
{
    switch (index) {
    case 0:
        return version.major;

    case 1:
        return version.minor;

    case 2:
        return version.patch;

    case 3:
        return version.build;

    default:
        return -1;

    }
}

void PackageVersion::setVersionPart(int index, int value)
{
    switch (index) {
    case 0:
        version.major = value;
        break;

    case 1:
        version.minor = value;
        break;

    case 2:
        version.patch = value;
        break;

    case 3:
        version.build = value;
        break;

    default:
        break;
    }
}

QString PackageVersion::getVersionString() const
{
    return version.str;
}

void PackageVersion::setVersionString(const QString &str)
{
    version.str = str;
}

QString PackageVersion::getManifestJson() const
{
    return QJsonDocument(manifest).toJson(QJsonDocument::Compact);
}

void PackageVersion::setManifestJson(const QString &json)
{
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8(), &error);

    if (error.error != QJsonParseError::NoError)
        return;

    manifest = doc.object();
}

QString PackageDependency::getNameJson() const
{
    QJsonObject object;
    for (const auto &pair : name.m_names.asKeyValueRange())
        object.insert(pair.first, pair.second);
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

void PackageDependency::setNameJson(const QString &json)
{
    name.m_names.clear();

    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8(), &error);

    if (error.error != QJsonParseError::NoError)
        return;

    QJsonObject object = doc.object();
    for (const auto &pair : object.asKeyValueRange())
        name.m_names.insert(pair.first.toString(), pair.second.toString());
}

QString PackageDependency::getTypeString() const
{
    switch (type) {
    case UnknownDependency:
        return QString();

    case CspmDependency:
        return "cspm";

    case SystemPmDependency:
        return "spm";
    }

    return QString();
}

void PackageDependency::setTypeString(const QString &str)
{
    if (str == "cspm") {
        type = CspmDependency;
        return;
    }

    if (str == "spm") {
        type = SystemPmDependency;
        return;
    }

    type = UnknownDependency;
}