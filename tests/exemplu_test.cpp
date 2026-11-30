#undef NDEBUG
#include <cassert>

#include "ForestMap.h"
#include "HexCoord.h"

int main() {
    const HexCoord start{2, 2};
    assert(start.neighbour(Direction::East) == (HexCoord{2, 3}));
    for (const Direction direction : allDirections) {
        assert(start.distanceTo(start.neighbour(direction)) == 1);
    }
    assert(start.distanceTo(start) == 0);

    const HexCoord target{5, 7};
    assert(start.stepTowards(target).distanceTo(target) == start.distanceTo(target) - 1);
    const ForestMap valley{{"PPMPP",
                            "PPMPP",
                            "PPMPP",
                            "PPPPP"}, 50};
    const HexCoord from{0, 0};
    const HexCoord to{0, 4};
    const std::vector<HexCoord> route = valley.findRoute(from, to);
    assert(!route.empty() && route.back() == to);
    assert(static_cast<int>(route.size()) > from.distanceTo(to));
    for (const HexCoord& step : route) {
        assert(!(step == HexCoord{0, 2}) && !(step == HexCoord{1, 2}) && !(step == HexCoord{2, 2}));
    }

    const ForestMap walled{{"PPPPP",
                            "PMMPP",
                            "PMPMP",
                            "PMMPP",
                            "PPPPP"}, 50};
    assert(!walled.findRoute(from, HexCoord{4, 4}).empty());
    assert(walled.findRoute(from, HexCoord{2, 2}).empty());
    return 0;
}