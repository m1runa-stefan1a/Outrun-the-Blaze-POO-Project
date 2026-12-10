#include "Aircraft.h"
#include "GameErrors.h"
#include <utility>
#include <sstream>
#include <string>

namespace {
    constexpr int windWarningPercent = 80;
    constexpr int maxSpeed = 3;
    constexpr int bingoReserve = 2;
    std::ostream& operator<< (std::ostream& os, Aircraft::State state) {
        switch (state) {
            case Aircraft::State::AtBase:os << "AtBase"; break;
            case Aircraft::State::Grounded:os << "Grounded"; break;
            case Aircraft::State::Flying:os << "Flying"; break;
            case Aircraft::State::Refilling:os << "Refilling"; break;
            case Aircraft::State::Dropping:os << "Dropping"; break;
            case Aircraft::State::Hovering:os << "Hovering"; break;
            case Aircraft::State::Crashed:os << "Crashed"; break;
        }
        return os;
    }
    void printSpareFuel(std::ostream& os, int spare) {
        if (spare >= 0) {
            os << ", " << spare << " fuel to spare";
        } else {
            os << " - WARNING: " << -spare << " fuel short, it will crash before reaching base";
        }
    }
}
Aircraft::Aircraft(std::string name, int capacity, int maxWindKmh, int speed, int fuel, const HexCoord& base)
    : name_{std::move(name) + "-" + std::to_string(++createdCount_)}, payload_{capacity}, fuel_{fuel}, maxWindKmh_{maxWindKmh}, speed_{speed}, base_{base}, position_{base}, destination_{base} {
    if (maxWindKmh_ <= 0) {
        throw InvalidSetupError{name_ + ": wind limit must be greater than zero"};
    }
    if (speed_ < 1 || speed_ > maxSpeed) {
        throw InvalidSetupError{name_ + ": speed must be between 1 and " + std::to_string(maxSpeed) + " sectors per step"};
    }
}
void Aircraft::sendTo(const HexCoord& destination, const ForestMap& map) {
    requireNotCrashed();
    planRoute(destination, map);
}
void Aircraft::returnToBase(const ForestMap& map) {
    requireNotCrashed();
    planRoute(base_, map);
}
void Aircraft::planRoute(const HexCoord& destination, const ForestMap& map) {
    std::vector<HexCoord> route = map.findRoute(position_, destination);
    if (route.empty() && !(position_ == destination)) {
        std::ostringstream sector;
        sector << destination;
        if (!map.isFlyable(destination)) {
            throw OrderRefusedError{OrderRefusedError::Reason::MountainTarget,
                name_ + " can't fly to " + sector.str() + ": it is a mountain"};
        }
        throw OrderRefusedError{OrderRefusedError::Reason::WalledInTarget,
            name_ + " can't reach " + sector.str() + ": it is surrounded by mountains"};
    }
    route_ = std::move(route);
    destination_ = destination;
}

void Aircraft::advance(const WindConditions& wind) {
    if (state_ == State::Crashed) {
        return;
    }
    if (isAtBase()) {
        fuel_.refuel();
    }
    if (!canFlyIn(wind)) {
        if (isAtBase()) {
            state_ = State::Grounded;
            return;
        }else {
            state_ =State::Crashed;
        }
        return;
    }
    if (hasArrived()) {
        if (isAtBase()) {
            state_ = State::AtBase;
        } else {
            state_ = State::Hovering;
            burnFuel(1);
        }
        return;
    }
    if (isAtBase()) {
        stats_.recordSortie();
    }
    int moved = 0;
    for (; moved < speed_ && !hasArrived(); ++moved) {
        position_ = route_.front();
        route_.erase(route_.begin());
    }
    state_ = State::Flying;
    stats_.recordFlight(moved);
    burnFuel(moved);
}
void Aircraft::burnFuel(int amount) {
    stats_.recordFuel(fuel_.burn(amount));
    if (fuel_.isEmpty() && !isAtBase()) {
        state_ = State::Crashed;
    }
}
void Aircraft::workOnStation(ForestMap& map, int refillPerStep, int dropPerStep) {
    if (isOnStation()) {
        doWorkOnStation(map, refillPerStep, dropPerStep);
    } else if (state_ == State::AtBase) {
        doWorkAtBase(refillPerStep);
    }
}
void Aircraft::doWorkAtBase(int /*refillPerStep*/) {}
bool Aircraft::canFlyIn(const WindConditions& wind) const {
    return wind.speedKmh() <= maxWindKmh_;
}
bool Aircraft::hasArrived() const {
    return position_ == destination_;
}
bool Aircraft::isOnStation() const {
    return state_ != State::Crashed && hasArrived() && !isAtBase();
}

bool Aircraft::hasWater() const {
    return !payload_.isEmpty();
}
bool Aircraft::isTankFull() const {
    return payload_.isFull();
}
const HexCoord& Aircraft::position() const {
    return position_;
}
bool Aircraft::isAirborne() const {
    return state_ != State::Crashed && !isAtBase();
}
bool Aircraft::isCrashed() const {
    return state_ == State::Crashed;
}
std::optional<HexCoord> Aircraft::location() const {
    if (isCrashed()) {
        return std::nullopt;
    }
    return position_;
}
const std::string& Aircraft::name() const {
    return name_;
}
const FlightStats& Aircraft::stats() const {
    return stats_;
}
void Aircraft::describe(std::ostream& os) const {
    os << name_ << " [" << state_ << "]: speed " << speed_ << ", max wind " << maxWindKmh_ << " km/h, base " << base_<< ", tank " << payload_ << ", fuel " << fuel_;
    printDetails(os);
    if (isCrashed()) {
        os << " - lost in action";
    } else if (!isAtBase()) {
        os << " - airborne, " << base_.distanceTo(position_) << " sector(s) from base in a straight line";
    }
}
void Aircraft::reportWindRisk(const WindConditions& wind, std::ostream& os) const {
    if (isAtBase() && !isCrashed() && !canFlyIn(wind)) {
        os << "\n[DISPATCH] " << name_ << " is grounded: wind " << wind.speedKmh() << " km/h is above its limit of " << maxWindKmh_ << " km/h";
    }
    if (isAirborne() && wind.speedKmh()*100 >= maxWindKmh_* windWarningPercent) {
        os << "\n[DISPATCH] WARNING: " << name_ << " - wind " << wind.speedKmh()<<" km/h is close to its limit of "<<maxWindKmh_<<" km/h, consider recall";
    }
}
void Aircraft::reportFuelRisk(const ForestMap& map, std::ostream& os) const {
    if (!isAirborne() || destination_ == base_) {
        return;
    }
    const int toBase = static_cast<int>(map.findRoute(position_, base_).size());
    if (fuel_.remaining() < toBase) {
        os << "\n[DISPATCH] WARNING: " << name_ << " - fuel " << fuel_.remaining() << " is not enough to reach base (" << toBase << " sectors away)";
    } else if (fuel_.remaining() <= toBase + bingoReserve) {
        os << "\n[DISPATCH] BINGO FUEL: " << name_ << " - fuel " << fuel_.remaining() << ", base is " << toBase << " sectors away, recall now";
    }
}
void Aircraft::reportRoundTrip(const ForestMap& map, std::ostream& os) const {
    if (destination_ == base_) {
        return;
    }
    const int there = static_cast<int>(route_.size());
    const int back = static_cast<int>(map.findRoute(destination_, base_).size());
    if (fuel_.remaining() < there + back) {
        os << "[DISPATCH] WARNING: " << name_ << " can't make it there and back - the trip needs " << there + back
           << " fuel (" << there << " there, " << back << " back), it has " << fuel_.remaining() << '\n';
    }
}
void Aircraft::describeRange(const ForestMap& map, std::ostream& os) const {
    os << *this;
    if (isCrashed()) {
        os << "\nlost in action, no range left";
        return;
    }
    const int fuel = fuel_.remaining();
    os << "\nfuel left for " << fuel << " sector(s)";
    if (isAtBase() && hasArrived()) {
        os << "\nfrom its base it can reach targets up to " << fuel / 2 << " sector(s) away and come back";
    } else if (destination_ == base_) {
        const int back = static_cast<int>(route_.size());
        os << "\nreturning to base: " << back << " sector(s) by route";
        printSpareFuel(os, fuel - back);
    } else if (hasArrived()) {
        const int back = static_cast<int>(map.findRoute(position_, base_).size());
        os << "\non station: base is " << back << " sector(s) away by route";
        printSpareFuel(os, fuel - back);
        if (fuel > back) {
            os << "\nit can stay " << fuel - back << " more step(s) above the target before it must head back";
        }
    } else {
        const int there = static_cast<int>(route_.size());
        const int back = static_cast<int>(map.findRoute(destination_, base_).size());
        os << "\nto the target: " << there << " sector(s), then " << back << " back to base - " << there + back << " in total";
        printSpareFuel(os, fuel - there - back);
    }
}
void Aircraft::requireBaseOn(const ForestMap& map) const {
    if (!map.contains(base_) || !map.isFlyable(base_)) {
        std::ostringstream where;
        where << base_;
        throw InvalidSetupError{name_ + ": its base " + where.str() + " is off the map or on a mountain"};
    }
}
void Aircraft::refill(int portion) {
    requireOnStation("refill");
    payload_.refill(portion);
    state_ = State::Refilling;
}
int Aircraft::dropWater(int requested) {
    requireOnStation("dropWater");
    state_ = State::Dropping;
    const int released = payload_.release(requested);
    stats_.recordDrop(released);
    return released;
}
void Aircraft::reloadAtBase(int portion) {
    if (state_ != State::AtBase) {
        throw SimulationError{name_ + " can only reload at its base"};
    }
    payload_.refill(portion);
}

bool Aircraft::isAtBase() const {
    return position_ == base_;
}
void Aircraft::requireOnStation(const char* action) const {
    if (!isOnStation()) {
        throw SimulationError{name_ + " can't " + action + ": not above the target"};
    }
}
void Aircraft::requireNotCrashed() const {
    if (state_ == State::Crashed) {
        throw OrderRefusedError{OrderRefusedError::Reason::AircraftLost,
    name_ + " has crashed and no longer accepts commands"};
    }
}
std::ostream& operator<< (std::ostream& os, const Aircraft& aircraft) {
    os << aircraft.name_ << " [" << aircraft.state_ << "] at " << aircraft.position_;
    if (!aircraft.hasArrived() && !aircraft.isCrashed()) {
        os << " -> " << aircraft.destination_;
    }
    os << ", tank " << aircraft.payload_ << ", fuel " << aircraft.fuel_;
    aircraft.printDetails(os);
    return os;
}
