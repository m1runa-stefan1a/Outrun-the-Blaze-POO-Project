#include "WildfireSector.h"
#include "GameErrors.h"
#include <algorithm>
#include <stdexcept>

namespace {
    constexpr int ignitionHeat = 100;
    constexpr int startIntensity = 10;
    constexpr int intensityGrowth = 10;
    constexpr int denseForestGrowth = 5;
    constexpr int grassGrowth = 25;
    constexpr int maxIntensity = 100;
    constexpr int litersPerIntensityPoint =20;
}
WildfireSector::WildfireSector(const HexCoord& position, Terrain terrain)
    :position_{position}, terrain_{terrain}{}
void WildfireSector::ignite() {
    if (!isBurnable()) {
        throw SimulationError{"this terrain can't burn"};
    }
    if (canIgnite()) {
        state_=State::Burning;
        intensity_=startIntensity;
    }
}
void WildfireSector::addHeat(int amount) {
    if (canIgnite()) {
        heat_+=amount;
    }
}
void WildfireSector::advanceFire() {
    if (wetSteps_ > 0) {
        --wetSteps_;
        return;
    }
    switch (state_) {
        case State::Intact:
            if (canIgnite()&&heat_>=ignitionThreshold()) {
                ignite();
            }
            break;
        case State::Burning:
            if (intensity_>=maxIntensity) {
                state_=State::Burned;
                intensity_=0;
            } else {
                intensity_ = std::min(maxIntensity,intensity_+growthPerStep());
            }
            break;
        case State::Burned:
            break;
    }
}
void WildfireSector::douse(int liters) {
    if (liters<0) {
        throw SimulationError{"water quantity can't be negative"};
    }
    if (state_!=State::Burning) {
        return;
    }
    intensity_-=liters/litersPerIntensityPoint;
    if (intensity_<=0) {
        state_=State::Intact;
        intensity_= 0;
        heat_=0;
    }
}

void WildfireSector::soak(int steps) {
    if (steps <= 0) {
        throw SimulationError{"soak steps must be greater than zero"};
    }
    if (state_ == State::Intact && isBurnable()) {
        wetSteps_ = std::max(wetSteps_,steps);
        heat_=0;
    }
}
bool WildfireSector::applyRetardant() {
    if (state_ != State::Intact || !isBurnable() || hasRetardant_) {
        return false;
    }
    hasRetardant_ = true;
    heat_ = 0;
    return true;
}

int WildfireSector::heatOutput(int humidityPercent) const {
    if (state_!=State::Burning) {
        return 0;
    }
    return intensity_ *(100-humidityPercent)/100;
}
bool WildfireSector::isLost() const {
    return state_ != State::Intact;
}
bool WildfireSector::isBurning() const {
    return state_ == State::Burning;
}
bool WildfireSector::isLake() const {
    return terrain_==Terrain::Lake;
}
bool WildfireSector::isCabin() const {
    return terrain_==Terrain::Cabin;
}
const HexCoord& WildfireSector::position() const {
    return position_;
}
bool WildfireSector::isBurnable() const {
    return terrain_ != Terrain::Lake && terrain_ != Terrain::Rock && terrain_ != Terrain::Mountain;
}
bool WildfireSector::isFlyable() const {
    return terrain_ != Terrain::Mountain;
}
bool WildfireSector::canIgnite() const {
    return isBurnable() && state_ == State::Intact && wetSteps_ == 0 && !hasRetardant_;
}
int WildfireSector::ignitionThreshold() const {
    if (terrain_ == Terrain::Grass) {
        return ignitionHeat / 2;
    }
    return ignitionHeat;
}
int WildfireSector::growthPerStep() const {
    switch (terrain_) {
        case Terrain::Grass: return grassGrowth;
        case Terrain::DenseForest: return denseForestGrowth;
        default: return intensityGrowth;
    }
}
std::ostream& operator<<(std::ostream& os, const WildfireSector& sector) {
    if (sector.state_ == WildfireSector::State::Burning) {
        return os << '*';
    }
    if (sector.state_ == WildfireSector::State::Burned) {
        return os << '#';
    }
    if (sector.terrain_ != WildfireSector::Terrain::Cabin) {
        if (sector.hasRetardant_) {
            return os << 'R';
        }
        if (sector.wetSteps_ > 0) {
            return os << 'W';
        }
    }
    switch (sector.terrain_) {
        case WildfireSector::Terrain::Forest: os << 'P'; break;
        case WildfireSector::Terrain::DenseForest: os << 'D'; break;
        case WildfireSector::Terrain::Grass: os << 'I'; break;
        case WildfireSector::Terrain::Rock: os << 'S'; break;
        case WildfireSector::Terrain::Mountain: os << 'M'; break;
        case WildfireSector::Terrain::Lake: os << '~'; break;
        case WildfireSector::Terrain::Cabin: os << 'C'; break;
    }
    return os;
}