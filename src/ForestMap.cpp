#include "ForestMap.h"
#include "GameErrors.h"
#include <algorithm>
#include <iomanip>
#include <queue>
#include <sstream>

namespace {
    constexpr int cellWidth = 5;
    WildfireSector::Terrain terrainFromSymbol(char symbol) {
        switch (symbol) {
            case 'P': return WildfireSector::Terrain::Forest;
            case 'D': return WildfireSector::Terrain::DenseForest;
            case 'I': return WildfireSector::Terrain::Grass;
            case 'S': return WildfireSector::Terrain::Rock;
            case 'M': return WildfireSector::Terrain::Mountain;
            case 'L': return WildfireSector::Terrain::Lake;
            case 'C': return WildfireSector::Terrain::Cabin;
            default:
                throw InvalidSetupError{std::string{"unknown terrain symbol '"} + symbol + "' on the map"};
        }
    }

int heatToward(int heat, Direction toward, const WindConditions& wind) {
        const int speed = wind.speedKmh();
        int percent = 100 - speed;
        if (toward == wind.blowsToward()) {
            percent = 100 + 2 * speed;
        } else if (toward == opposite(wind.blowsToward())) {
            percent = 100 - 2 * speed;
        }
        return heat * std::max(0,percent)/100;
    }
    std::string aircraftMarker(const HexCoord& where, const std::vector<std::optional<HexCoord>>& aircraft) {
        std::string marker;
        for (std::size_t i = 0; i < aircraft.size(); ++i) {
            if (aircraft[i].has_value() && *aircraft[i] == where) {
                if (!marker.empty()) {
                    return marker + "+";
                }
                marker = std::to_string(i);
            }
        }
        return marker;
    }
};
ForestMap::ForestMap(const std::vector<std::string>& layout, int humidityPercent)
    :rowCount_{static_cast<int>(layout.size())},
    colCount_{layout.empty()?0:static_cast<int>(layout.front().size())},
    humidityPercent_{humidityPercent} {
    if (rowCount_ == 0 || colCount_ == 0) {
        throw InvalidSetupError{"the map is empty"};
    }
    if (humidityPercent_ <0 || humidityPercent_ > 100) {
        throw InvalidSetupError{"humidity must be between 0 and 100"};
    }
    for (int row =0; row < rowCount_; ++row) {
        const std::string& line = layout[static_cast<std::size_t>(row)];
        if (static_cast<int>(line.size()) != colCount_) {
            throw InvalidSetupError{"all map rows must have the same length"};
        }
        for (int col = 0; col<colCount_; ++col) {
            sectors_.emplace_back(HexCoord{row, col}, terrainFromSymbol(line[static_cast<std::size_t>(col)]));
        }
    }
}
void ForestMap::ignite(const HexCoord& where) {
    sectors_[indexOf(where)].ignite();
}

bool ForestMap::contains(const HexCoord &where) const {
    return where.isInside(rowCount_, colCount_);
}

void ForestMap::spreadFire(const WindConditions& wind) {
    std::vector<int> incoming(sectors_.size(),0);
    for ( const WildfireSector& sector : sectors_) {
        const int heat = sector.heatOutput(humidityPercent_);
        if (heat == 0) {
            continue;
        }
        for (const Direction direction : allDirections) {
            const HexCoord target = sector.position().neighbour(direction);
            if (target.isInside(rowCount_, colCount_)) {
                incoming[target.indexIn(colCount_)] += heatToward(heat, direction, wind);

            }
        }
    }
    for (std::size_t i=0; i<sectors_.size(); ++i) {
        sectors_[i].addHeat(incoming[i]);
        sectors_[i].advanceFire();
    }
}

void ForestMap::douse(const HexCoord& where, int liters) {
    sectors_[indexOf(where)].douse(liters);
}
void ForestMap::soak(const HexCoord& where, int steps) {
    sectors_[indexOf(where)].soak(steps);
}
bool ForestMap::applyRetardant(const HexCoord& where) {
    return sectors_[indexOf(where)].applyRetardant();
}

bool ForestMap::isLake(const HexCoord& where) const {
    return sectors_[indexOf(where)].isLake();
}
bool ForestMap::isBurning(const HexCoord& where) const {
    return sectors_[indexOf(where)].isBurning();
}
bool ForestMap::isBurnable(const HexCoord& where) const {
    return sectors_[indexOf(where)].isBurnable();
}
bool ForestMap::isFlyable(const HexCoord& where) const {
    return sectors_[indexOf(where)].isFlyable();
}
bool ForestMap::hasActiveFire() const {
    return std::any_of(sectors_.begin(), sectors_.end(),
        [](const WildfireSector& sector) { return sector.isBurning(); });
}
int ForestMap::lostPercent() const {
    const auto burnable = std::count_if(sectors_.begin(), sectors_.end(),
    [](const WildfireSector& sector) { return sector.isBurnable(); });
    if (burnable==0) {
        return 0;
    }
    const auto lost = std::count_if(sectors_.begin(), sectors_.end(),
        [](const WildfireSector& sector) { return sector.isLost(); });
    return static_cast<int>(lost*100/burnable);
}
int ForestMap::lostCount() const {
    return static_cast<int>(std::count_if(sectors_.begin(), sectors_.end(),
        [](const WildfireSector& sector) { return sector.isLost(); }));
}

bool ForestMap::isCabinLost() const {
    return std::any_of(sectors_.begin(), sectors_.end(),
        [](const WildfireSector& sector) { return sector.isCabin() && sector.isLost(); });
}
int ForestMap::burningCount() const {
    return static_cast<int>(std::count_if(sectors_.begin(), sectors_.end(),
        [](const WildfireSector& sector) { return sector.isBurning(); }));
}

bool ForestMap::isCabinThreatened() const {
    for (const WildfireSector& sector : sectors_) {
        if (!sector.isCabin()||sector.isLost()) {
            continue;
        }
        for (const Direction direction : allDirections) {
            const HexCoord near = sector.position().neighbour(direction);
            if (contains(near) && isBurning(near)) {
                return true;
            }
        }
    }
    return false;
}
std::vector<HexCoord> ForestMap::findRoute(const HexCoord& from, const HexCoord& to) const {
    const std::size_t start = indexOf(from);
    const std::size_t goal = indexOf(to);
    if (!sectors_[goal].isFlyable()) {
        return {};
    }
    const std::size_t notVisited = sectors_.size();
    std::vector<std::size_t> cameFrom(sectors_.size(), notVisited);
    std::queue<std::size_t> frontier;
    frontier.push(start);
    cameFrom[start] = start;
    while (!frontier.empty()) {
        const std::size_t current = frontier.front();
        frontier.pop();
        if (current == goal) {
            break;
        }
        for (const Direction direction : allDirections) {
            const HexCoord next = sectors_[current].position().neighbour(direction);
            if (!contains(next)) {
                continue;
            }
            const std::size_t nextIndex = indexOf(next);
            if (cameFrom[nextIndex] != notVisited || !sectors_[nextIndex].isFlyable()) {
                continue;
            }
            cameFrom[nextIndex] = current;
            frontier.push(nextIndex);
        }
    }
    if (cameFrom[goal] == notVisited) {
        return {};
    }
    std::vector<HexCoord> route;
    for (std::size_t at = goal; at != start; at = cameFrom[at]) {
        route.push_back(sectors_[at].position());
    }
    std::reverse(route.begin(), route.end());
    return route;
}

std::size_t ForestMap::indexOf(const HexCoord& where) const {
    if (!contains(where)) {
        throw SimulationError{"position is not on the map"};
    }
    return where.indexIn(colCount_);
}

void ForestMap::printWithAircraft(std::ostream& os, const std::vector<std::optional<HexCoord>>& aircraft) const {
    const std::string separator = "\n" + std::string(static_cast<std::size_t>(3 + colCount_ * (cellWidth + 1) - 1), '-');
    os << "   ";
    for (int col = 0; col < colCount_; ++col) {
        os << std::right << std::setw(3) << col << std::string(cellWidth - 2, ' ');
    }
    for (int row = 0; row < rowCount_; ++row) {
        os << separator << '\n' << std::right << std::setw(2) << row << ' ';
        for (int col = 0; col < colCount_; ++col) {
            const HexCoord where{row, col};
            std::string symbol = aircraftMarker(where, aircraft);
            if (symbol.empty()) {
                std::ostringstream text;
                text << sectors_[indexOf(where)];
                symbol = text.str();
            }
            if (col > 0) {
                os << '|';
            }
            if (row % 2 == 0) {
                os << ' ' << std::left << std::setw(cellWidth - 1) << symbol;
            } else {
                os << std::right << std::setw(cellWidth - 1) << symbol << ' ';
            }
        }
    }
    os << separator << std::right << "\nhumidity " << humidityPercent_ << "%, lost " << lostPercent() << "%";
}

std::ostream& operator<<(std::ostream& os, const ForestMap& map) {
    map.printWithAircraft(os, {});
    return os;
}