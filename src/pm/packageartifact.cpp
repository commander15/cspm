#include "packageartifact.h"

QString PackageArtifact::url() const
{
    return data.value("url").toString();
}

QString PackageArtifact::sha256() const
{
    if (checksumAlgorithm() == "sha256")
        return checksum();

    return QString();
}

QString PackageArtifact::checksum() const
{
    if (!data.contains("checksum"))
        return QString();

    QString checksum = data.value("checksum").toString();
    if (checksum.contains(':'))
        return checksum.section(':', -1, -1);

    return checksum;
}

QString PackageArtifact::checksumAlgorithm() const
{
    if (!data.contains("checksum"))
        return QString();

    QString checksum = data.value("checksum").toString();
    if (checksum.contains(':'))
        return checksum.section(':', 0, 0);

    return (checksum.isEmpty() ? QString() : QStringLiteral("sha256"));
}

PackageSource PackageArtifact::toSource() const
{
    return to<PackageSource>();
}

PackageBinary PackageArtifact::toBinary() const
{
    return to<PackageBinary>();
}

void PackageArtifact::fill(const QJsonObject &data)
{
    this->data.remove("type");
}