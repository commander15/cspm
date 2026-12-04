#include "package.h"

#include <QJsonObject>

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

QString PackageVersionDependency::getNameJson() const
{
    QJsonObject object;
    for (const auto &pair : name.m_names.asKeyValueRange())
        object.insert(pair.first, pair.second);
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

void PackageVersionDependency::setNameJson(const QString &json)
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

QString PackageVersionDependency::getTypeString() const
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

void PackageVersionDependency::setTypeString(const QString &str)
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