#ifndef PM_PACKAGE_H
#define PM_PACKAGE_H

#include <qeloquent/models/package.h>
#include <core/error.h>

#include <QObject>
#include <QVariantHash>

class Package : public Model, public ModelHelpers<Package>
{
    Q_GADGET
    Q_PROPERTY(QString name MEMBER name FINAL)
    Q_PROPERTY(QString displayName MEMBER displayName USER true FINAL)
    Q_PROPERTY(QString cmakeName MEMBER cmakeName FINAL)
    Q_PROPERTY(QString description MEMBER description FINAL)

public:
    Package() : Model(this) {}

    QString name;
    QString displayName;
    QString cmakeName;
    QString description;

    Q_INVOKABLE Relation<class PackageVersion> versions() const;

    Q_INVOKABLE void fillJson(const QJsonObject &data);
};

class PackageDependency : public Model, public ModelHelpers<PackageDependency>
{
    Q_GADGET
    Q_PROPERTY(QString nameJson READ nameJson WRITE setNameJson FINAL)
    Q_PROPERTY(QString version MEMBER version FINAL)
    Q_PROPERTY(QString type MEMBER type FINAL)
    Q_CLASSINFO("fillable", "nameJson, version, type, versionId")

public:
    PackageDependency() : Model(this) {}

    QString name() const { return names.value("default"); }

    QHash<QString, QString> names;
    QString version;
    QString type;

    Q_INVOKABLE void fill(const QJsonObject &data);

private:
    QString nameJson() const;
    void setNameJson(const QString &json);
};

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

class PackageBuildData
{
    Q_GADGET
    Q_PROPERTY(QString generator MEMBER generator FINAL)

public:
    QString generator;
    QHash<QString, QStringList> targets;
    QVariantHash variables;
    QStringList arguments;
    QVariantHash environment;
    QList<PackageDependency> dependencies;

    Q_INVOKABLE void fill(const QJsonObject &data);

    static PackageBuildData merge(const PackageBuildData &base, const PackageBuildData &other);
};

class PackageVersion : public Model, public ModelHelpers<PackageVersion>
{
    Q_GADGET
    Q_PROPERTY(QString version MEMBER version FINAL)
    Q_CLASSINFO("fillable", "version, manifestJson, packageId")

public:
    PackageVersion() : Model(this) {}

    QString version;
    QList<PackageDependency> dependencies;
    struct { PackageBuildData runtime; PackageBuildData dev; } build;
    QList<PackageArtifact> artifacts;

    PackageSource source() const;
    PackageBinary binary() const;
    QList<PackageBinary> binaries() const;

    Q_INVOKABLE void fill(const QJsonObject &data);
};

class PackageContext {
public:
    Package package;
    PackageVersion version;

    PackageSource source() const;
    PackageBinary binary() const;
    QList<PackageBinary> binaries() const;
    QList<PackageArtifact> artifacts() const;

    PackageBuildData build() const { return buildData(dev ? "dev" : "runtime", "dev"); }
    PackageBuildData buildData(const QString &name, const QString &fallback) const;

    QHash<QString, QString> environment;

    QString sourceDir;
    QString buildDir;
    QString installDir;
    QString packageDir;

    bool dev = false;
    bool cache = true;
    bool lowBandwidth = false;
};

class PackageResult
{
public:
    bool success() const { return m_exitCode == 0; }
    int exitCode() const { return m_exitCode; }
    PackageResult &exit(int exitCode) { m_exitCode = exitCode; return *this; }

    QString message() const { return (m_messages.isEmpty() ? Error::errorString(m_exitCode) : m_messages.first()); }
    PackageResult &message(const QString &msg) { m_messages = { msg }; return *this; }

    QStringList messages() const { return m_messages; }
    PackageResult &messages(const QStringList &msgs) { m_messages = msgs; return *this; }

    static PackageResult make(int code) { return PackageResult().exit(code); }
    static PackageResult make(int code, const QString &msg) { return PackageResult().exit(code).message(msg); }
    static PackageResult make(int code, const QStringList &msgs) { return PackageResult().exit(code).messages(msgs); }

private:
    int m_exitCode = 0;
    QStringList m_messages;
};

#endif // PM_PACKAGE_H
