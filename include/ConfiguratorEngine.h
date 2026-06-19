#pragma once
#include <vector>
#include <memory>
#include <set>
#include "Component.h"
#include "Constraint.h"
#include "Configuration.h"
#include "Database.h"

// Result of validating a Configuration against all loaded Constraints.
struct ValidationResult {
    bool valid;
    std::vector<std::string> violations;
};

// ConfiguratorEngine is the facade the rest of the program talks to.
// It owns the in-memory catalog (loaded from the DB once) and knows how
// to validate a Configuration against every registered Constraint,
// regardless of that constraint's concrete type (this is where the
// Strategy pattern in Constraint pays off: this method never changes
// when a new rule type is added).
class ConfiguratorEngine {
public:
    explicit ConfiguratorEngine(Database& db);

    const std::vector<Component>& catalog() const { return catalog_; }
    std::vector<std::string> categories() const;
    std::vector<Component> componentsInCategory(const std::string& category) const;

    ValidationResult validate(const Configuration& config) const;

    Database& database() { return db_; }

private:
    Database& db_;
    std::vector<Component> catalog_;
    std::vector<std::unique_ptr<Constraint>> rules_;
};
