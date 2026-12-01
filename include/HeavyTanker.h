#ifndef HEAVY_TANKER_H
#define HEAVY_TANKER_H
#include "Aircraft.h"

class HeavyTanker : public Aircraft {
public:
    HeavyTanker(std::string name, int capacity, int maxWindKmh, int speed, int fuel, const HexCoord& base);
    std::unique_ptr<Aircraft> clone() const override;
private:
    void doWorkOnStation(ForestMap& map, int refillPerStep, int dropPerStep) override;
    void doWorkAtBase(int refillPerStep) override;
    void printDetails(std::ostream& os) const override;
};
#endif