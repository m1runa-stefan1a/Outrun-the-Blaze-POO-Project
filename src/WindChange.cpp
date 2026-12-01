#include "WindChange.h"
#include "GameErrors.h"

WindChange::WindChange(int step, int speedKmh, std::optional<Direction> direction)
    : step_{step}, speedKmh_{speedKmh}, direction_{direction} {
    if (step_ <= 0) {
        throw InvalidSetupError{"a wind change must happen at a step greater than zero"};
    }
    if (speedKmh_ < 0) {
        throw InvalidSetupError{"wind speed can't be negative"};
    }
}

bool WindChange::happensAt(int step) const {
    return step_ == step;
}
bool WindChange::isAfter(int step) const {
    return step_ > step;
}
bool WindChange::isBefore(const WindChange& other) const {
    return step_ < other.step_;
}
int WindChange::stepsAfter(int step) const {
    return step_ - step;
}
WindConditions WindChange::applyTo(const WindConditions& current) const {
    return WindConditions{direction_.value_or(current.blowsToward()), speedKmh_};
}
std::ostream& operator<<(std::ostream& os, const WindChange& change) {
    os << change.speedKmh_ << "km/h";
    if (change.direction_.has_value()) {
        os << " towards "<< *change.direction_;
    }
    os<< " at step "<<change.step_;
    return os;
}