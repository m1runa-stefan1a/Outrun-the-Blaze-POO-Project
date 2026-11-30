#include "FuelTank.h"
#include "GameErrors.h"
#include <algorithm>

namespace {
    constexpr int stepsToFullTank = 4;
}
FuelTank::FuelTank(int capacity) : capacity_{capacity}, current_{capacity} {
    if (capacity_ <= 0) {
        throw InvalidSetupError("fuel capacity must be greater than zero");
    }
}
int FuelTank::burn(int amount) {
    if (amount < 0) {
        throw SimulationError{"burned fuel can't be negative"};
    }
    const int burned = std::min(amount, current_);
    current_ -= burned;
    return burned;
}

void FuelTank::refuel() {
    const int portion = (capacity_ + stepsToFullTank - 1) / stepsToFullTank;
    current_ = std::min(capacity_, current_ + portion);
}

bool FuelTank::isEmpty() const {
    return current_ == 0;
}

int FuelTank::remaining() const {
    return current_;
}

std::ostream& operator<<(std::ostream& os, const FuelTank& tank) {
    os << tank.current_ << '/' << tank.capacity_;
    return os;
}