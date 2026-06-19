#include "ConfiguratorEngine.h"
#include <set>

ConfiguratorEngine::ConfiguratorEngine(Database& db) : db_(db) {
    catalog_ = db_.loadComponents();
    rules_ = db_.loadConstraints();
}

std::vector<std::string> ConfiguratorEngine::categories() const {
    std::set<std::string> seen;
    std::vector<std::string> result;
    for (const auto& c : catalog_) {
        if (seen.insert(c.category()).second) result.push_back(c.category());
    }
    return result;
}

std::vector<Component> ConfiguratorEngine::componentsInCategory(const std::string& category) const {
    std::vector<Component> result;
    for (const auto& c : catalog_) {
        if (c.category() == category) result.push_back(c);
    }
    return result;
}

ValidationResult ConfiguratorEngine::validate(const Configuration& config) const {
    ValidationResult result{true, {}};
    for (const auto& rule : rules_) {
        if (!rule->isSatisfied(config)) {
            result.valid = false;
            result.violations.push_back(rule->violationMessage());
        }
    }
    return result;
}
