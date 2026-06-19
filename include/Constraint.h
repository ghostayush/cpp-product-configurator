#pragma once
#include <string>
#include <memory>
#include "Configuration.h"

// Abstract base class for a business rule that a Configuration must satisfy.
// This is the Strategy pattern: ConfiguratorEngine doesn't care HOW a rule
// is checked, only that every Constraint can answer isSatisfied() and
// describe itself. New rule types can be added without touching the engine.
class Constraint {
public:
    virtual ~Constraint() = default;
    virtual bool isSatisfied(const Configuration& config) const = 0;
    virtual std::string describe() const = 0;
    virtual std::string violationMessage() const = 0;
};

// "If component A is selected, component B must also be selected."
// e.g. Engine=V8 requires Cooling=HeavyDuty
class RequiresConstraint : public Constraint {
public:
    RequiresConstraint(int triggerComponentId, std::string triggerLabel,
                        int requiredComponentId, std::string requiredLabel);

    bool isSatisfied(const Configuration& config) const override;
    std::string describe() const override;
    std::string violationMessage() const override;

private:
    int triggerComponentId_;
    std::string triggerLabel_;
    int requiredComponentId_;
    std::string requiredLabel_;
};

// "Component A and component B cannot both be selected."
// e.g. Chassis=Compact excludes Engine=V8 (engine too big for the chassis)
class ExcludesConstraint : public Constraint {
public:
    ExcludesConstraint(int componentAId, std::string labelA,
                        int componentBId, std::string labelB);

    bool isSatisfied(const Configuration& config) const override;
    std::string describe() const override;
    std::string violationMessage() const override;

private:
    int componentAId_;
    std::string labelA_;
    int componentBId_;
    std::string labelB_;
};

// "A selection is mandatory in this category before the configuration is valid."
// e.g. every product must have an Engine selected.
class RequiredCategoryConstraint : public Constraint {
public:
    explicit RequiredCategoryConstraint(std::string category);

    bool isSatisfied(const Configuration& config) const override;
    std::string describe() const override;
    std::string violationMessage() const override;

private:
    std::string category_;
};
