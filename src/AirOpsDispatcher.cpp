#include "AirOpsDispatcher.h"
#include "RetardantTanker.h"
#include "GameErrors.h"
#include <utility>
#include <algorithm>
#include <iomanip>

AirOpsDispatcher::AirOpsDispatcher(std::vector<std::unique_ptr<Aircraft>> fleet, int refillPerStep, int dropPerStep)
        : fleet_{std::move(fleet)}, refillPerStep_{refillPerStep}, dropPerStep_{dropPerStep} {
        if (fleet_.empty()) {
            throw InvalidSetupError{"a mission needs at least one aircraft"};
        }
        if (refillPerStep_ <= 0 || dropPerStep_ <= 0) {
            throw InvalidSetupError{"refill and drop rates must be greater than zero"};
        }
}
AirOpsDispatcher::AirOpsDispatcher(const AirOpsDispatcher& other)
    : refillPerStep_{other.refillPerStep_}, dropPerStep_{other.dropPerStep_} {
    fleet_.reserve(other.fleet_.size());
    for (const std::unique_ptr<Aircraft>& aircraft : other.fleet_) {
        fleet_.push_back(aircraft->clone());
    }
}

AirOpsDispatcher& AirOpsDispatcher::operator=(AirOpsDispatcher other) {
    swap(*this, other);
    return *this;
}

void swap(AirOpsDispatcher& first, AirOpsDispatcher& second) noexcept {
    using std::swap;
    swap(first.fleet_, second.fleet_);
    swap(first.refillPerStep_, second.refillPerStep_);
    swap(first.dropPerStep_, second.dropPerStep_);
}
void AirOpsDispatcher::dispatch(std::size_t aircraftIndex, const HexCoord& target, const ForestMap& map, std::ostream& os) {
    if (!map.contains(target)) {
        throw CommandError{"this sector is not on the map"};
    }
    Aircraft& aircraft = aircraftAt(aircraftIndex);
    aircraft.sendTo(target, map);
    aircraft.reportRoundTrip(map, os);
    if (dynamic_cast<const RetardantTanker*>(&aircraft) != nullptr && map.isBurning(target)) {
        os << "[DISPATCH] WARNING: retardant does not put out fires - drop it on the forest in front of the fire\n";
    }
}

void AirOpsDispatcher::recall(std::size_t aircraftIndex, const ForestMap& map) {
    aircraftAt(aircraftIndex).returnToBase(map);
}

void AirOpsDispatcher::advance(const WindConditions& wind, ForestMap& map) {
    for (const std::unique_ptr<Aircraft>& aircraft : fleet_) {
        aircraft->advance(wind);
        aircraft->workOnStation(map, refillPerStep_, dropPerStep_);
    }
}
std::size_t AirOpsDispatcher::fleetSize() const {
    return fleet_.size();
}
int AirOpsDispatcher::crashedCount() const {
    return static_cast<int>(std::count_if(fleet_.begin(), fleet_.end(),
        [](const std::unique_ptr<Aircraft>& aircraft) { return aircraft->isCrashed(); }));
}
void AirOpsDispatcher::suggestAircraft(std::ostream& os) const {
    os << "aircraft that can still take orders:";
    bool anyLeft = false;
    for (std::size_t i = 0; i < fleet_.size(); ++i) {
        if (!fleet_[i]->isCrashed()) {
            os << "\n " << i << ". " << *fleet_[i];
            anyLeft = true;
        }
    }
    if (!anyLeft) {
        os << " none - the whole fleet is lost";
    }
}
void AirOpsDispatcher::describeFleet(std::ostream& os) const {
    os << "=== FLEET STATUS ===";
    for (std::size_t i = 0; i < fleet_.size(); ++i) {
        os << "\n " << i << ". ";
        fleet_[i]->describe(os);
    }
}
void AirOpsDispatcher::describeStats(std::ostream& os) const {
    os << "=== FLIGHT STATS ===\n"
       << std::left << std::setw(12) << "aircraft"
       << std::right << std::setw(9) << "sectors" << std::setw(9) << "sorties"
       << std::setw(9) << "liters" << std::setw(7) << "fuel" << '\n';
    for (const std::unique_ptr<Aircraft>& aircraft : fleet_) {
        os << std::left << std::setw(12) << aircraft->name() << aircraft->stats() << '\n';
    }
    const auto best = std::max_element(fleet_.begin(), fleet_.end(),
        [](const std::unique_ptr<Aircraft>& first, const std::unique_ptr<Aircraft>& second) {
            return first->stats().litersDropped() < second->stats().litersDropped();
        });
    if ((*best)->stats().litersDropped() == 0) {
        os << "aircraft of the mission: none - nothing was dropped\n";
    } else {
        os << "aircraft of the mission: " << (*best)->name() << " (" << (*best)->stats().litersDropped() << " L dropped)\n";
    }
}
void AirOpsDispatcher::reportRisks(const WindConditions& wind, const ForestMap& map, std::ostream& os) const {
    for (const std::unique_ptr<Aircraft>& aircraft : fleet_) {
        aircraft->reportWindRisk(wind, os);
        aircraft->reportFuelRisk(map, os);
    }
}
void AirOpsDispatcher::describeRange(std::size_t aircraftIndex, const ForestMap& map, std::ostream& os) const {
    requireAircraft(aircraftIndex);
    fleet_[aircraftIndex]->describeRange(map, os);
}
void AirOpsDispatcher::reportWindLimits(const WindConditions& wind, std::ostream& os) const {
    int tooStrong = 0;
    for (const std::unique_ptr<Aircraft>& aircraft : fleet_) {
        if (!aircraft->isCrashed() && !aircraft->canFlyIn(wind)) {
            os << (tooStrong == 0 ? " | too strong for: " : ", ") << aircraft->name();
            ++tooStrong;
        }
    }
    if (tooStrong == 0) {
        os << " | all aircraft can fly";
    }
}
std::vector<std::optional<HexCoord>> AirOpsDispatcher::locations() const {
    std::vector<std::optional<HexCoord>> result;
    result.reserve(fleet_.size());
    for (const std::unique_ptr<Aircraft>& aircraft : fleet_) {
        result.push_back(aircraft->location());
    }
    return result;
}
void AirOpsDispatcher::describeCallsigns(std::ostream& os) const {
    os << "aircraft:";
    for (std::size_t i = 0; i < fleet_.size(); ++i) {
        os << ' ' << i << '=' << fleet_[i]->name();
        if (fleet_[i]->isCrashed()) {
            os << "(crashed)";
        }
    }
}
void AirOpsDispatcher::requireBasesOn(const ForestMap& map) const {
    for (const std::unique_ptr<Aircraft>& aircraft : fleet_) {
        aircraft->requireBaseOn(map);
    }
}
Aircraft& AirOpsDispatcher::aircraftAt(std::size_t aircraftIndex) {
    requireAircraft(aircraftIndex);
    return *fleet_[aircraftIndex];
}
void AirOpsDispatcher::requireAircraft(std::size_t aircraftIndex) const {
    if (aircraftIndex >= fleet_.size()) {
        throw CommandError{"there is no aircraft number " + std::to_string(aircraftIndex)};
    }
}
std::ostream& operator<<(std::ostream& os, const AirOpsDispatcher& dispatcher) {
    os << "fleet(" << dispatcher.fleet_.size() << " aircraft): ";
    for (std::size_t i = 0; i < dispatcher.fleet_.size(); ++i) {
        os << "\n " << i << ". " << *dispatcher.fleet_[i];
    }
    return os;

}