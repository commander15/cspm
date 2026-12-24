#ifndef PACKAGECONTEXT_H
#define PACKAGECONTEXT_H

#include <core/error.h>
#include <pm/packageartifact.h>
#include <pm/packagebuild.h>
#include <qeloquent/models/package.h>

#include <QObject>
#include <QVariantHash>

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

#endif // PACKAGECONTEXT_H
