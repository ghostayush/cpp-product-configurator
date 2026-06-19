#include "Constraint.h"

// ---------------- RequiresConstraint ----------------

RequiresConstraint::RequiresConstraint(int triggerComponentId, std::string triggerLabel,
                                        int requiredComponentId, std::string requiredLabel)
    : triggerComponentId_(triggerComponentId), triggerLabel_(std::move(triggerLabel)),
      requiredComponentId_(requiredComponentId), requiredLabel_(std::move(requiredLabel)) {}

bool RequiresConstraint::isSatisfied(const Configuration& config) const {
    // Rule only applies if the trigger is actually selected.
    if (!config.hasComponent(triggerComponentId_)) return true;
    return config.hasComponent(requiredComponentId_);
}

std::string RequiresConstraint::describe() const {
    return triggerLabel_ + " requires " + requiredLabel_;
}

std::string RequiresConstraint::violationMessage() const {
    return "'" + triggerLabel_ + "' requires '" + requiredLabel_ + "' to also be selected.";
}

// ---------------- ExcludesConstraint ----------------

ExcludesConstraint::ExcludesConstraint(int componentAId, std::string labelA,
                                        int componentBId, std::string labelB)
    : componentAId_(componentAId), labelA_(std::move(labelA)),
      componentBId_(componentBId), labelB_(std::move(labelB)) {}

bool ExcludesConstraint::isSatisfied(const Configuration& config) const {
    bool hasA = config.hasComponent(componentAId_);
    bool hasB = config.hasComponent(componentBId_);
    return !(hasA && hasB); // violated only if BOTH are present
}

std::string ExcludesConstraint::describe() const {
    return labelA_ + " excludes " + labelB_;
}

std::string ExcludesConstraint::violationMessage() const {
    return "'" + labelA_ + "' and '" + labelB_ + "' cannot be selected together.";
}

// ---------------- RequiredCategoryConstraint ----------------

RequiredCategoryConstraint::RequiredCategoryConstraint(std::string category)
    : category_(std::move(category)) {}

bool RequiredCategoryConstraint::isSatisfied(const Configuration& config) const {
    return config.componentInCategory(category_).has_value();
}

std::string RequiredCategoryConstraint::describe() const {
    return category_ + " selection is mandatory";
}

std::string RequiredCategoryConstraint::violationMessage() const {
    return "You must select a component in category '" + category_ + "'.";
}
