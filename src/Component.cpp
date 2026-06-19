#include "Component.h"
#include <sstream>
#include <iomanip>

Component::Component(int id, std::string category, std::string name, double price)
    : id_(id), category_(std::move(category)), name_(std::move(name)), price_(price) {}

std::string Component::describe() const {
    std::ostringstream oss;
    oss << category_ << ": " << name_
        << " ($" << std::fixed << std::setprecision(2) << price_ << ")";
    return oss.str();
}
