#ifndef MISSION_H
#define MISSION_H
#include <cstddef>
#include <ostream>
#include <string>
#include <vector>

#include "AirOpsDispatcher.h"
#include "ForestMap.h"
#include "HexCoord.h"
#include "MissionReport.h"
#include "WindConditions.h"
#include "WeatherForecast.h"

class Mission {
public:
    enum class Status{InProgress, Won, Lost};
    enum class Difficulty{Easy, Medium, Hard};
    Mission(std::string name, Difficulty difficulty, WeatherForecast weather, ForestMap map, AirOpsDispatcher dispatcher, const std::vector<HexCoord>& fires, int timeLimit);
    Mission(const Mission& other);
    Mission& operator=(const Mission& other);
    ~Mission();
    void dispatch(std::size_t tankerIndex, const HexCoord& target, std::ostream& os);
    void recall(std::size_t tankerIndex);
    void advance();
    Status status() const;
    MissionReport report() const;
    void describe(std::ostream& os) const;
    void describeStatus(std::ostream& os) const;
    void describeStats(std::ostream& os) const;
    void describeAircraft(std::size_t tankerIndex, std::ostream& os) const;
    void describeForecast(std::ostream& os) const;
    void describeMap(std::ostream& os) const;
    void suggestAircraft(std::ostream& os) const;
    friend std::ostream& operator<<(std::ostream& os, const Mission& mission);
private:
    void reportAlerts(std::ostream& os) const;
    std::string name_;
    Difficulty difficulty_;
    WeatherForecast weather_;
    ForestMap map_;
    AirOpsDispatcher dispatcher_;
    int timeLimit_;
    int elapsed_=0;
};
#endif