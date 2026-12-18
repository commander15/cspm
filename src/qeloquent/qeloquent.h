#ifndef QELOQUENT_ENTRYPOINT_H
#define QELOQUENT_ENTRYPOINT_H

#include <QEloquent/connection.h>
#include <QEloquent/migrator.h>

void registerMigrations();

class QEloquentBridge {
public:
    static QEloquent::Result<QEloquent::Connection> init(const QString &dbFileName)
    {
        using namespace QEloquent;

        // Open database
        Connection con = Connection::addConnection("pm_db", "sqlite", dbFileName);
        if (!con.open())
            return failWith(QEloquent::Error::fromSqlError(con.lastError()));

        // Migrate
        const Result<int> migratorInit = Migrator::init(con.name());
        if (!migratorInit)
            return failWith(migratorInit.error());

        registerMigrations();
        const Result<int> migrations = Migrator::migrate();
        if (!migrations)
            return failWith(migrations.error());

        return con;
    }
};

#endif // QELOQUENT_ENTRYPOINT_H
