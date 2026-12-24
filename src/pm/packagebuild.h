#ifndef PACKAGEBUILD_H
#define PACKAGEBUILD_H

#include <qeloquent/models/package.h>

#include <QObject>
#include <QVariantHash>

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


#endif // PACKAGEBUILD_H
