#include "Configuration.h"
#include <sstream>
#include <iomanip>

void Configuration::select(const Component& component) {
    byCategory_[component.category()] = component; // overwrite prior pick in this category
}

void Configuration::deselectCategory(const std::string& category) {
    byCategory_.erase(category);
}

bool Configuration::hasComponent(int componentId) const {
    for (const auto& [category, comp] : byCategory_) {
        if (comp.id() == componentId) return true;
    }
    return false;
}

std::optional<Component> Configuration::componentInCategory(const std::string& category) const {
    auto it = byCategory_.find(category);
    if (it == byCategory_.end()) return std::nullopt;
    return it->second;
}

double Configuration::totalPrice() const {
    double total = 0.0;
    for (const auto& [category, comp] : byCategory_) {
        total += comp.price();
    }
    return total;
}

std::string Configuration::describe() const {
    std::ostringstream oss;
    if (byCategory_.empty()) {
        oss << "(no selections yet)";
        return oss.str();
    }
    for (const auto& [category, comp] : byCategory_) {
        oss << "  - " << comp.describe() << "\n";
    }
    oss << "  Total: $" << std::fixed << std::setprecision(2) << totalPrice();
    return oss.str();
}
