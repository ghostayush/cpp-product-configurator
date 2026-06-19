#pragma once
#include <vector>
#include <map>
#include <optional>
#include "Component.h"

// A Configuration is the set of components a user has currently selected
// while building a product. It enforces "one selection per category"
// (you can't pick two engines) but otherwise just stores selections;
// cross-category business rules live in Constraint subclasses, not here.
class Configuration {
public:
    // Selects a component, replacing any prior selection in the same category.
    void select(const Component& component);

    // Removes the selection for a given category, if any.
    void deselectCategory(const std::string& category);

    bool hasComponent(int componentId) const;
    std::optional<Component> componentInCategory(const std::string& category) const;

    const std::map<std::string, Component>& selections() const { return byCategory_; }

    double totalPrice() const;

    // Pretty-print all current selections.
    std::string describe() const;

private:
    std::map<std::string, Component> byCategory_; // category -> selected Component
};
