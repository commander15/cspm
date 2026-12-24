#include "qeloquent.h"

#include "migrations/v1_migrations.h"

#include <QEloquent/connection.h>
#include <QEloquent/migrator.h>
#include <QEloquent/migration.h>
#include <QEloquent/seeder.h>

using namespace QEloquent;

Result<Connection> QEloquentBridge::init(const QString &dbFileName)
{
    // Open database
    Connection con = Connection::addConnection("pm_db", "sqlite", dbFileName);
    if (!con.open())
        return failWith(QEloquent::Error::fromSqlError(con.lastError()));

    const Result<int> migratorInit = Migrator::init(con.name());
    if (!migratorInit)
        return failWith(migratorInit.error());

    // Migrate
    const Result<int> migrations = migrate();
    if (!migrations)
        return failWith(migrations.error());

    // Seed
    const Result<int> seeders = migrate();
    if (!seeders)
        return failWith(seeders.error());

    return con;
}

Result<int> QEloquentBridge::migrate()
{
    Migration::enableAutoRegistration();

    _v_1_0_0_migrations();

    Migration::disableAutoRegistration();
    return Migrator::migrate();
}

QEloquentBridge::Result<int> QEloquentBridge::seed()
{
    Seeder::enableAutoRegistration();

    // ...

    Seeder::disableAutoRegistration();
    return Seeder::runAll();
}
