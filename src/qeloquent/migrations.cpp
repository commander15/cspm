#include <QEloquent/migration.h>
#include <QEloquent/queryrunner.h>

#include <QSqlQuery>

using namespace QEloquent;

void _v_1_0_0_migrations()
{
    Migration::createTable("packages", [](TableBlueprint &table) {
        table.id();
        table.string("name");
        table.string("display_name");
        table.string("cmake_name");
        table.string("description");
        table.timestamp("registered_at");
        table.timestamp("updated_at").nullable();
    });

    Migration::createTable("package_versions", [](TableBlueprint &table) {
        table.id();
        table.foreignId("package_id").references("id").on("packages").onDelete(ForeignKeyDefinition::Cascade);
        table.integer("version_major");
        table.integer("version_minor");
        table.integer("version_patch").nullable();
        table.integer("version_build").nullable();
        table.string("version_str", 30);
        table.string("manifest_json");
        table.timestamp("registered_at");
        table.timestamp("updated_at").nullable();
        table.timestamp("installed_at").nullable();
    });

    Migration::createTable("package_dependencies", [](TableBlueprint &table) {
        table.id();
        table.foreignId("package_id").references("id").on("packages").onDelete(ForeignKeyDefinition::Cascade);
        table.foreignId("version_id").references("id").on("package_versions").onDelete(ForeignKeyDefinition::Cascade);
        table.string("name_json");
        table.string("version", 30);
        table.string("type", 10);
        table.timestamp("registered_at");
        table.timestamp("updated_at").nullable();
    });

    Migration::create("create_packages_fts_table", [] {
        const QString stmt = "CREATE VIRTUAL TABLE IF NOT EXISTS packages_fts USING fts5(name, display_name, cmake_name, description)";
        auto result = QueryRunner::exec(stmt);
        if (!result)
            throw new SchemaException(stmt, result.error());
    }, [] {
        Schema::dropIfExists("packages_fts");
    });
}

void registerMigrations()
{
    Migration::enableAutoRegistration();

    _v_1_0_0_migrations();

    Migration::disableAutoRegistration();
}