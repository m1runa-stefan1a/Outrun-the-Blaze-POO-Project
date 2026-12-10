#include "Mission.h"
#include "GameErrors.h"
#include <sstream>
#include <utility>

namespace {
    constexpr int maxLostPercent = 25;
    constexpr int lostWarningPercent = 20;
    std::ostream& operator<<(std::ostream& os, Mission::Status status) {
        switch (status) {
            case Mission::Status::InProgress: os << "In Progress"; break;
            case Mission::Status::Won: os << "Won"; break;
            case Mission::Status::Lost: os << "Lost"; break;
        }
        return os;
    }
    std::ostream& operator<<(std::ostream& os, Mission::Difficulty difficulty) {
        switch (difficulty) {
            case Mission::Difficulty::Easy: os << "Easy"; break;
            case Mission::Difficulty::Medium: os << "Medium"; break;
            case Mission::Difficulty::Hard: os << "Hard"; break;
        }
        return os;
    }
}
Mission::Mission(std::string name, Difficulty difficulty, WeatherForecast weather, ForestMap map, AirOpsDispatcher dispatcher, const std::vector<HexCoord>& fires, int timeLimit)
    : name_{std::move(name)}, difficulty_{difficulty}, weather_{std::move(weather)}, map_{std::move(map)}, dispatcher_{std::move(dispatcher)}, timeLimit_{timeLimit} {
    if (timeLimit_ <= 0) {
        throw InvalidSetupError{name_ + ": the time limit must be greater than 0"};
    }
    if (fires.empty()) {
        throw InvalidSetupError{name_ + ": a mission needs at least one fire"};
    }
    dispatcher_.requireBasesOn(map_);
    for (const HexCoord& fire : fires) {
        if (!map_.contains(fire) || !map_.isBurnable(fire)) {
            std::ostringstream where;
            where << fire;
            throw InvalidSetupError{name_ + ": the fire at " + where.str() + " is off the map or on terrain that can't burn"};
        }
        map_.ignite(fire);
    }
}
Mission::Mission(const Mission& other) = default;
Mission& Mission::operator=(const Mission& other) {
    if (this != &other) {
        name_=other.name_;
        difficulty_=other.difficulty_;
        weather_=other.weather_;
        map_=other.map_;
        dispatcher_=other.dispatcher_;
        timeLimit_=other.timeLimit_;
        elapsed_=other.elapsed_;
    }
    return *this;
}
Mission::~Mission() = default;

void Mission::dispatch(std::size_t tankerIndex, const HexCoord &target, std::ostream& os) {
    dispatcher_.dispatch(tankerIndex, target, map_, os);
}

void Mission::recall(std::size_t tankerIndex) {
    dispatcher_.recall(tankerIndex, map_);
}

void Mission::advance() {
    if (status()!= Status::InProgress) {
        throw SimulationError{name_ + ": the mission has already ended"};
    }
    weather_.update(elapsed_ + 1);
    dispatcher_.advance(weather_.current(), map_);
    map_.spreadFire(weather_.current());
    ++elapsed_;
}

Mission::Status Mission::status() const {
    if (map_.isCabinLost()||map_.lostPercent()>maxLostPercent) {
        return Status::Lost;
    }
    if (!map_.hasActiveFire()||elapsed_>= timeLimit_) {
        return Status::Won;
    }
    return Status::InProgress;
}

MissionReport Mission::report() const {
    const Status result = status();
    if (result == Status::InProgress) {
        throw SimulationError{name_ + ": the report is available only after the mission ends"};
    }
    return MissionReport{name_, result == Status::Won, map_.lostCount(),dispatcher_.crashedCount(), timeLimit_ - elapsed_};
}

void Mission::describe(std::ostream& os) const {
    os << name_ << " [" << difficulty_ << "] - " << dispatcher_.fleetSize() << " aircraft, "
       << timeLimit_ << " steps";
}
void Mission::describeStatus(std::ostream& os) const {
    os << "=== MISSION STATUS: " << name_ << " ===\n"
       << "step " << elapsed_ << " of " << timeLimit_ << " (" << timeLimit_ - elapsed_ << " remaining)\n"
       << "current " << weather_ << '\n'
       << "forest lost: " << map_.lostPercent() << "% (mission lost above " << maxLostPercent << "%), "
       << map_.burningCount() << " sector(s) burning\n";
    dispatcher_.describeFleet(os);
}
void Mission::describeStats(std::ostream& os) const {
    dispatcher_.describeStats(os);
}
void Mission::suggestAircraft(std::ostream& os) const {
    dispatcher_.suggestAircraft(os);
}

void Mission::describeAircraft(std::size_t tankerIndex, std::ostream& os) const {
    dispatcher_.describeRange(tankerIndex, map_, os);
}
void Mission::describeForecast(std::ostream& os) const {
    os << "=== WIND FORECAST: " << name_ << " ===\n"
       << "now (step " << elapsed_ << "): " << weather_.current();
    dispatcher_.reportWindLimits(weather_.current(), os);
    WindConditions wind = weather_.current();
    int shown = 0;
    for (const WindChange& change : weather_.upcoming()) {
        if (change.isAfter(timeLimit_)) {
            break;
        }
        wind = change.applyTo(wind);
        os << "\nin " << change.stepsAfter(elapsed_) << " step(s): " << wind;
        dispatcher_.reportWindLimits(wind, os);
        ++shown;
    }
    if (shown == 0) {
        os << "\nno more wind changes until the end of the mission";
    }
}
void Mission::describeMap(std::ostream& os) const {
    os << "=== MAP: " << name_ << " | step " << elapsed_ << '/' << timeLimit_ << " | " << weather_.current() << " ===\n";
    map_.printWithAircraft(os, dispatcher_.locations());
    os << '\n';
    dispatcher_.describeCallsigns(os);
    os << "\nnumbers show where each aircraft is, + means more aircraft in the same sector";
}
void Mission::reportAlerts(std::ostream &os) const {
    if (status() != Status::InProgress) {
        return;
    }
    dispatcher_.reportRisks(weather_.current(), map_, os);
    os << "\n[DISPATCH] fire: " <<map_.burningCount()<<" sectors burning, "<< map_.lostPercent() <<"% of the forest is lost (mission lost above "<<maxLostPercent<<"%)";
    if (map_.lostPercent() >= lostWarningPercent) {
        os<< "\n[DISPATCH] WARNING: forest loss is close to the limit!";
    }
    if (map_.isCabinThreatened()) {
        os<< "\n[DISPATCH] WARNING: fire next to the cabin!";
    }
}

std::ostream& operator << (std::ostream& os, const Mission& mission) {
    os<< "=== "<<mission.name_<<" ["<<mission.difficulty_<<"] | step " <<mission.elapsed_ <<'/'<<mission.timeLimit_<< " | "
    <<mission.weather_ <<" | " <<mission.status()<<" ===\n"<<mission.map_<<'\n'<<mission.dispatcher_;
    mission.reportAlerts(os);
    return os;
}
