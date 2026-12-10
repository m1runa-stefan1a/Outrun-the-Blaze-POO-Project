#ifndef AIR_OPS_DISPATCHER_H
#define AIR_OPS_DISPATCHER_H
#include <cstddef>
#include <memory>
#include <optional>
#include <ostream>
#include <vector>

#include "Aircraft.h"
#include "ForestMap.h"
#include "HexCoord.h"
#include "WindConditions.h"

class AirOpsDispatcher {
public:
    AirOpsDispatcher(std::vector<std::unique_ptr<Aircraft>> fleet, int refillPerStep, int dropPerStep);
    AirOpsDispatcher(const AirOpsDispatcher& other);
    AirOpsDispatcher(AirOpsDispatcher&& other) noexcept = default;
    AirOpsDispatcher& operator=(AirOpsDispatcher other);
    ~AirOpsDispatcher() = default;
    friend void swap(AirOpsDispatcher& first, AirOpsDispatcher& second) noexcept;
    void dispatch(std::size_t aircraftIndex, const HexCoord& target, const ForestMap& map, std::ostream& os);
    void recall(std::size_t aircraftIndex, const ForestMap& map);
    void advance(const WindConditions& wind, ForestMap& map);
    int crashedCount() const;
    std::size_t fleetSize() const;
    void describeFleet(std::ostream& os) const;
    void describeStats(std::ostream& os) const;
    void reportRisks(const WindConditions& wind, const ForestMap& map, std::ostream& os) const;
    void describeRange(std::size_t aircraftIndex, const ForestMap& map, std::ostream& os) const;
    void reportWindLimits(const WindConditions& wind, std::ostream& os) const;
    std::vector<std::optional<HexCoord>> locations() const;
    void describeCallsigns(std::ostream& os) const;
    void suggestAircraft(std::ostream& os) const;
    void requireBasesOn(const ForestMap& map) const;
    friend std::ostream& operator<<(std::ostream& os, const AirOpsDispatcher& dispatcher);
private:
    Aircraft& aircraftAt(std::size_t aircraftIndex);
    void requireAircraft(std::size_t aircraftIndex) const;
    std::vector<std::unique_ptr<Aircraft>> fleet_;
    int refillPerStep_;
    int dropPerStep_;
};
#endif