#pragma once
#include <string>
#include <vector>
#include <memory>
#include <sqlite3.h>
#include "Component.h"
#include "Constraint.h"
#include "Configuration.h"

// Database is a thin repository layer: it is the ONLY class that knows
// SQL exists. Everything else in the program (ConfiguratorEngine, main)
// talks in terms of Component / Constraint / Configuration objects.
// This keeps persistence concerns separate from business logic.
class Database {
public:
    explicit Database(const std::string& path);
    ~Database();

    // Creates tables if they don't already exist (idempotent).
    void initSchema();

    // Wipes and reloads sample catalog + rule data (used for demo/reset).
    void seedSampleCatalog();

    std::vector<Component> loadComponents() const;
    std::vector<std::unique_ptr<Constraint>> loadConstraints() const;

    // Persist a named configuration (overwrites if name already exists).
    void saveConfiguration(const std::string& name, const Configuration& config);

    // Returns nullopt-like empty optional behavior via bool return.
    bool loadConfiguration(const std::string& name, Configuration& outConfig) const;

    std::vector<std::string> listSavedConfigurations() const;

private:
    sqlite3* db_ = nullptr;
    void exec(const std::string& sql);
};
