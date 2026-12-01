#include "HeavyTanker.h"
#include <utility>

HeavyTanker::HeavyTanker(std::string name, int capacity, int maxWindKmh, int speed, int fuel, const HexCoord& base)
    : Aircraft{std::move(name), capacity, maxWindKmh, speed, fuel, base} {}

std::unique_ptr<Aircraft> HeavyTanker::clone() const {
    return std::make_unique<HeavyTanker>(*this);
}

void HeavyTanker::doWorkOnStation(ForestMap& map, int /*refillPerStep*/, int dropPerStep) {
    const HexCoord& where = position();
    if (!hasWater() || !map.isBurning(where)) {
        return;
    }
    map.douse(where, dropWater(dropPerStep));
    for (const Direction direction : allDirections) {
        const HexCoord next = where.neighbour(direction);
        if (hasWater() && map.contains(next) && map.isBurning(next)) {
            map.douse(next, dropWater(dropPerStep / 2));
        }
    }
}

void HeavyTanker::doWorkAtBase(int refillPerStep) {
    if (!isTankFull()) {
        reloadAtBase(refillPerStep);
    }
}
void HeavyTanker::printDetails(std::ostream& os) const {
    os << ", heavy tanker (reloads only at base, also drops half a load on every burning neighbour)";
}