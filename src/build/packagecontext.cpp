#include "packagecontext.h"

#include <utils/json.h>

PackageSource PackageContext::source() const
{
    const auto artifacts = this->artifacts();
    auto it = std::find_if(artifacts.begin(), artifacts.end(), [](const PackageArtifact &artifact) {
        return artifact.name == "source" || artifact.type == "git";
    });

    return (it == artifacts.end() ? PackageSource() : it->toSource());
}

PackageBinary PackageContext::binary() const
{
    for (const PackageArtifact &artifact : artifacts()) {
        if (artifact.type != "binary")
            continue;

        const PackageBinary bin = artifact.toBinary();

#ifdef Q_OS_LINUX
        if (bin.system() != "linux")
            continue;
#elif defined(Q_OS_WIN)
        if (bin.system() != "windows")
            continue;
#endif

        if (bin.arch() != QSysInfo::buildCpuArchitecture())
            continue;

        return bin;
    }

    return PackageBinary();
}

QList<PackageBinary> PackageContext::binaries() const
{
    QList<PackageBinary> binaries;
    for (const PackageArtifact &artifact : artifacts())
        if (artifact.type == "binary")
            binaries.append(artifact.toBinary());
    return binaries;
}

QList<PackageArtifact> PackageContext::artifacts() const
{
    const QJsonObject manifest = version.manifest;
    return JSON::transform<PackageArtifact>(manifest["artifacts"].toObject(), [](const QPair<QString, QJsonValue> &item) {
        PackageArtifact a = JSON::make<PackageArtifact>(item.second.toObject());
        a.name = item.first;
        return a;
    });
}

PackageBuildData PackageContext::buildData(const QString &name, const QString &fallback) const
{
    const QJsonObject buildObject = version.manifest.value("build").toObject();

    const PackageBuildData base = JSON::make<PackageBuildData>(buildObject);
    if (!buildObject.contains(name))
        return base;

    auto buildProfiles = JSON::transformHash<QString, PackageBuildData>(buildObject, [](const QPair<QString, QJsonValue> &item) {
        return QPair<QString, PackageBuildData>({ item.first, JSON::make<PackageBuildData>(item.second.toObject()) });
    });

    const PackageBuildData target = PackageBuildData::merge(base, buildProfiles.value(name, buildProfiles.value(fallback)));
    return target;
}
