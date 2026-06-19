#include "Database.h"
#include <stdexcept>
#include <iostream>
#include <map>

Database::Database(const std::string& path) {
    if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK) {
        std::string msg = sqlite3_errmsg(db_);
        sqlite3_close(db_);
        throw std::runtime_error("Failed to open database: " + msg);
    }
}

Database::~Database() {
    if (db_) sqlite3_close(db_);
}

void Database::exec(const std::string& sql) {
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        std::string msg = errMsg ? errMsg : "unknown error";
        sqlite3_free(errMsg);
        throw std::runtime_error("SQL error: " + msg + " | statement: " + sql);
    }
}

void Database::initSchema() {
    exec(R"(
        CREATE TABLE IF NOT EXISTS components (
            id INTEGER PRIMARY KEY,
            category TEXT NOT NULL,
            name TEXT NOT NULL,
            price REAL NOT NULL DEFAULT 0
        );
    )");

    exec(R"(
        CREATE TABLE IF NOT EXISTS constraints (
            id INTEGER PRIMARY KEY,
            type TEXT NOT NULL,            -- 'REQUIRES' | 'EXCLUDES' | 'REQUIRED_CATEGORY'
            component_a INTEGER,           -- FK -> components.id (nullable)
            component_b INTEGER,           -- FK -> components.id (nullable)
            category TEXT                  -- used only by REQUIRED_CATEGORY
        );
    )");

    exec(R"(
        CREATE TABLE IF NOT EXISTS saved_configurations (
            id INTEGER PRIMARY KEY,
            name TEXT NOT NULL UNIQUE,
            created_at TEXT DEFAULT (datetime('now'))
        );
    )");

    exec(R"(
        CREATE TABLE IF NOT EXISTS saved_configuration_items (
            config_id INTEGER NOT NULL REFERENCES saved_configurations(id) ON DELETE CASCADE,
            component_id INTEGER NOT NULL REFERENCES components(id)
        );
    )");
}

void Database::seedSampleCatalog() {
    exec("DELETE FROM saved_configuration_items;");
    exec("DELETE FROM saved_configurations;");
    exec("DELETE FROM constraints;");
    exec("DELETE FROM components;");

    exec(R"(
        INSERT INTO components (id, category, name, price) VALUES
            (1, 'Chassis', 'Compact',     8000),
            (2, 'Chassis', 'Standard',    11000),
            (3, 'Chassis', 'HeavyDuty',   15500),
            (4, 'Engine',  'I4',          3000),
            (5, 'Engine',  'V6',          4800),
            (6, 'Engine',  'V8',          7200),
            (7, 'Cooling', 'Standard',    400),
            (8, 'Cooling', 'HeavyDuty',   950),
            (9, 'Interior','Cloth',       600),
            (10,'Interior','Leather',     1800);
    )");

    exec(R"(
        INSERT INTO constraints (type, component_a, component_b, category) VALUES
            ('REQUIRES',  6, 8, NULL),         -- Engine V8 requires Cooling HeavyDuty
            ('EXCLUDES',  1, 6, NULL),         -- Chassis Compact excludes Engine V8
            ('REQUIRED_CATEGORY', NULL, NULL, 'Chassis'),
            ('REQUIRED_CATEGORY', NULL, NULL, 'Engine');
    )");
}

std::vector<Component> Database::loadComponents() const {
    std::vector<Component> result;
    const char* sql = "SELECT id, category, name, price FROM components ORDER BY category, id;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare loadComponents query");
    }
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        std::string category = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        std::string name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        double price = sqlite3_column_double(stmt, 3);
        result.emplace_back(id, category, name, price);
    }
    sqlite3_finalize(stmt);
    return result;
}

std::vector<std::unique_ptr<Constraint>> Database::loadConstraints() const {
    // Build a lookup so we can attach human-readable labels to each constraint.
    std::map<int, Component> byId;
    for (const auto& c : loadComponents()) byId[c.id()] = c;

    std::vector<std::unique_ptr<Constraint>> result;
    const char* sql = "SELECT type, component_a, component_b, category FROM constraints;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare loadConstraints query");
    }
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        std::string type = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));

        if (type == "REQUIRES") {
            int a = sqlite3_column_int(stmt, 1);
            int b = sqlite3_column_int(stmt, 2);
            result.push_back(std::make_unique<RequiresConstraint>(
                a, byId[a].describe(), b, byId[b].describe()));
        } else if (type == "EXCLUDES") {
            int a = sqlite3_column_int(stmt, 1);
            int b = sqlite3_column_int(stmt, 2);
            result.push_back(std::make_unique<ExcludesConstraint>(
                a, byId[a].describe(), b, byId[b].describe()));
        } else if (type == "REQUIRED_CATEGORY") {
            std::string category = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
            result.push_back(std::make_unique<RequiredCategoryConstraint>(category));
        }
    }
    sqlite3_finalize(stmt);
    return result;
}

void Database::saveConfiguration(const std::string& name, const Configuration& config) {
    exec("BEGIN TRANSACTION;");
    try {
        sqlite3_stmt* del = nullptr;
        sqlite3_prepare_v2(db_,
            "DELETE FROM saved_configuration_items WHERE config_id = "
            "(SELECT id FROM saved_configurations WHERE name = ?);", -1, &del, nullptr);
        sqlite3_bind_text(del, 1, name.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(del);
        sqlite3_finalize(del);

        sqlite3_stmt* upsert = nullptr;
        sqlite3_prepare_v2(db_,
            "INSERT INTO saved_configurations (name) VALUES (?) "
            "ON CONFLICT(name) DO UPDATE SET created_at = datetime('now');",
            -1, &upsert, nullptr);
        sqlite3_bind_text(upsert, 1, name.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(upsert);
        sqlite3_finalize(upsert);

        sqlite3_stmt* insertItem = nullptr;
        sqlite3_prepare_v2(db_,
            "INSERT INTO saved_configuration_items (config_id, component_id) "
            "VALUES ((SELECT id FROM saved_configurations WHERE name = ?), ?);",
            -1, &insertItem, nullptr);
        for (const auto& [category, comp] : config.selections()) {
            sqlite3_bind_text(insertItem, 1, name.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(insertItem, 2, comp.id());
            sqlite3_step(insertItem);
            sqlite3_reset(insertItem);
        }
        sqlite3_finalize(insertItem);

        exec("COMMIT;");
    } catch (...) {
        exec("ROLLBACK;");
        throw;
    }
}

bool Database::loadConfiguration(const std::string& name, Configuration& outConfig) const {
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(db_,
        "SELECT c.id, c.category, c.name, c.price FROM components c "
        "JOIN saved_configuration_items sci ON sci.component_id = c.id "
        "JOIN saved_configurations sc ON sc.id = sci.config_id "
        "WHERE sc.name = ?;", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);

    bool found = false;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        found = true;
        int id = sqlite3_column_int(stmt, 0);
        std::string category = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        std::string compName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        double price = sqlite3_column_double(stmt, 3);
        outConfig.select(Component(id, category, compName, price));
    }
    sqlite3_finalize(stmt);
    return found;
}

std::vector<std::string> Database::listSavedConfigurations() const {
    std::vector<std::string> names;
    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(db_, "SELECT name FROM saved_configurations ORDER BY created_at DESC;",
                        -1, &stmt, nullptr);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        names.emplace_back(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)));
    }
    sqlite3_finalize(stmt);
    return names;
}
