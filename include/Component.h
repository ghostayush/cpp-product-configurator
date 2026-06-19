#pragma once
#include <string>

// A Component represents one selectable item within a category,
// e.g. category="Engine", name="V8", price=4500.0
// This is the atomic unit that gets added to a Configuration.
class Component {
public:
    Component() = default;
    Component(int id, std::string category, std::string name, double price);

    int id() const { return id_; }
    const std::string& category() const { return category_; }
    const std::string& name() const { return name_; }
    double price() const { return price_; }

    // Human readable label, e.g. "Engine: V8 ($4500.00)"
    std::string describe() const;

private:
    int id_ = -1;
    std::string category_;
    std::string name_;
    double price_ = 0.0;
};
