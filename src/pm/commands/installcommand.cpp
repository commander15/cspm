#include "installcommand.h"

#include <QCommandLineParser>

#define INSTALL_DEV           "dev"
#define INSTALL_NO_CACHE      "no-cache"
#define INSTALL_LOW_BANDWIDTH "lowband"
#define INSTALL_YES_ALL       "y"

InstallCommand::InstallCommand()
    : manager(this)
{}

void InstallCommand::init(QCommandLineParser &parser)
{
    QCommandLineOption dev(INSTALL_DEV, "install dev package");
    QCommandLineOption noCache(INSTALL_NO_CACHE, "disable caching");
    QCommandLineOption lowBand(INSTALL_LOW_BANDWIDTH, "poor connection");
    QCommandLineOption yesToAll(INSTALL_YES_ALL, "yes to all");
    parser.addOptions({ dev, noCache, lowBand, yesToAll });

    parser.addPositionalArgument("package", "package name");
}

int InstallCommand::run(QCommandLineParser &parser)
{
    const QStringList packageNames = manager.prepareInstall(parser.positionalArguments());
    if (packageNames.isEmpty())
        return 0;

    QList<QPair<QString, QString>> packages;
    std::transform(packageNames.begin(), packageNames.end(), std::back_inserter(packages), [](const QString &packageName) {
        if (packageName.contains('@')) {
            QString name = packageName.section('@', 0, -2);
            QString version = packageName.section('@', -1, -1);
            return QPair<QString, QString>({ name, version });
        }

        return QPair<QString, QString>({ packageName, QString() });
    });

    const PackageManager::InstallOptions options = {
        .dev = parser.isSet(INSTALL_DEV),
        .cache = !parser.isSet(INSTALL_NO_CACHE),
        .lowBandwidth = parser.isSet(INSTALL_LOW_BANDWIDTH)
    };

    return 0;
}

int InstallCommand::installPackages(const QList<QPair<QString, QString>> &packageNames, const PackageManager::InstallOptions &options)
{

    for (const QPair<QString, QString> &packageName : packageNames) {
        int result = manager.install(packageName.first, options);

        // We add a new line and flush
        console.out << Qt::endl;

        if (result != 0) return result;
    }

    return -1;
}
