#ifndef PACKAGEARTIFACT_H
#define PACKAGEARTIFACT_H

#include <QObject>
#include <QVariantHash>

class PackageArtifact
{
    Q_GADGET
    Q_PROPERTY(QString name MEMBER name FINAL)
    Q_PROPERTY(QVariantHash data MEMBER data FINAL)
    Q_PROPERTY(QString type MEMBER type FINAL)
    Q_CLASSINFO("generic", "true")

public:
    QString name;
    QVariantHash data;
    QString type;

    QString url() const;

    QString sha256() const;
    QString checksum() const;
    QString checksumAlgorithm() const;

    bool hasData(const QString &key) const
    { return data.contains(key); }

    class PackageSource toSource() const;
    class PackageBinary toBinary() const;

    template<typename T>
    T to() const {
        T target;
        static_cast<PackageArtifact &>(target) = *this;
        return target;
    }

    Q_INVOKABLE void fill(const QJsonObject &data);
};

class PackageSource : public PackageArtifact
{
    Q_GADGET

public:
    QString repository() const { return data.value("repository").toString(); }

    bool hasTag() const { return hasData("tag"); }
    QString tag() const { return data.value("tag").toString(); }
};

class PackageBinary : public PackageArtifact
{
    Q_GADGET

public:
    QString system() const { return data.value("system").toString(); }

    QString arch() const
    {
        const QString a = data.value("arch").toString();

        // To comply with QSysInfo
        if (a == "amd64")
            return "x86_64";

        return a;
    }

    QString toolchain() const { return data.value("toolchain").toString(); }
};

#endif // PACKAGEARTIFACT_H
