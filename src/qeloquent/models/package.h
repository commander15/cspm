#ifndef PACKAGE_H
#define PACKAGE_H

#include "model.h"

struct Version {
    int major = 0;
    int minor = 0;
    int patch = 0;
    int build = 0;
    QString str;
};

class Package : public Model, public ModelHelpers<Package>
{
    Q_GADGET
    Q_PROPERTY(QString name READ name WRITE setName FINAL)
    Q_PROPERTY(QString displayName READ displayName WRITE setDisplayName FINAL)
    Q_PROPERTY(QString cmakeName READ cmakeName WRITE setCmakeName FINAL)
    Q_PROPERTY(QString description READ description WRITE setDescription FINAL)
    Q_CLASSINFO("orm:createdAtField", "registered_at")

public:
    Package() : Model(this) {}

    QString name() const { return m_name; }
    void setName(const QString &name) { m_name = name; }

    QString displayName() const { return (m_displayName.isEmpty() ? m_name : m_displayName); }
    void setDisplayName(const QString &name) { m_displayName = name; }

    QString cmakeName() const { return (m_cmakeName.isEmpty() ? m_name : m_cmakeName); }
    void setCmakeName(const QString &name) { m_cmakeName = name; }

    QString description() const { return m_description; }
    void setDescription(const QString &desc) { m_description = desc; }

    Q_INVOKABLE Relation<class PackageDependency> dependencies() const
    { return hasMany<PackageDependency>(); }

    Q_INVOKABLE Relation<class PackageVersion> versions() const
    { return hasMany<PackageVersion>(); }

private:
    QString m_name;
    QString m_displayName;
    QString m_cmakeName;
    QString m_description;
};

class PackageVersion : public Model, public ModelHelpers<PackageVersion>
{
    Q_GADGET
    Q_PROPERTY(int versionMajor READ getVersionMajor WRITE setVersionMajor FINAL)
    Q_PROPERTY(int versionMinor READ getVersionMinor WRITE setVersionMinor FINAL)
    Q_PROPERTY(int versionPatch READ getVersionPatch WRITE setVersionPatch FINAL)
    Q_PROPERTY(int versionBuild READ getVersionBuild WRITE setVersionBuild FINAL)
    Q_PROPERTY(QString versionStr READ getVersionString WRITE setVersionString FINAL)
    Q_PROPERTY(QString manifestJson READ getManifestJson WRITE setManifestJson FINAL)
    Q_PROPERTY(Timestamp installedAt MEMBER installedAt)
    Q_CLASSINFO("orm:dynamic", "package_id")
    Q_CLASSINFO("orm:createdAtField", "registered_at")

public:
    PackageVersion() : Model(this) {}

    Version version;

    QJsonObject manifest;
    Timestamp installedAt;

    Q_INVOKABLE Relation<class PackageDependency> dependencies() const
    { return hasMany<PackageDependency>(); }

private:
    int getVersionMajor() const { return getVersionPart(0); }
    void setVersionMajor(int value) { setVersionPart(0, value); }

    int getVersionMinor() const { return getVersionPart(1); }
    void setVersionMinor(int value) { setVersionPart(1, value); }

    int getVersionPatch() const { return getVersionPart(2); }
    void setVersionPatch(int value) { setVersionPart(2, value); }

    int getVersionBuild() const { return getVersionPart(3); }
    void setVersionBuild(int value) { setVersionPart(3, value); }

    int getVersionPart(int index) const;
    void setVersionPart(int index, int value);

    QString getVersionString() const;
    void setVersionString(const QString &str);

    QString getManifestJson() const;
    void setManifestJson(const QString &json);
};

class PackageDependency : public Model, public ModelHelpers<PackageDependency>
{
    Q_GADGET
    Q_PROPERTY(QString name READ getNameJson WRITE setNameJson FINAL)
    Q_PROPERTY(QString version MEMBER version FINAL)
    Q_PROPERTY(QString type READ getTypeString WRITE setTypeString FINAL)
    Q_CLASSINFO("orm:dynamic", "package_id, version_id")
    Q_CLASSINFO("orm:nameField", "name_json")
    Q_CLASSINFO("orm:createdAtField", "registered_at")

public:
    enum DependencyType {
        UnknownDependency,
        CspmDependency,
        SystemPmDependency
    };

    struct Name {
        QString name() const
        {
#ifdef Q_OS_LINUX
            const QString name = linuxName();
#elif defined(Q_OS_WIN)
            const QString name = windowsName();
#elif defined(Q_OS_MAC)
            const QString name = macName();
#endif
            return (name.isEmpty() ? defaultName() : name);
        }

        QString defaultName() const { return m_names["default"] ; }
        QString linuxName() const { return m_names["linux"]; }
        QString windowsName() const { return m_names["windows"]; }
        QString macName() const { return m_names["mac"]; }

        operator QString() const { return name(); }
        Name &operator=(const QMap<QString, QString> &o)
        {
            m_names = o;
            return *this;
        }

    private:
        QMap<QString, QString> m_names;
        friend PackageDependency;
    };

    PackageDependency() : Model(this) {}

    Name name;
    QString version;
    DependencyType type = UnknownDependency;

private:
    QString getNameJson() const;
    void setNameJson(const QString &json);

    QString getTypeString() const;
    void setTypeString(const QString &str);
};

#endif // PACKAGE_H
