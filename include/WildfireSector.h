#ifndef WILDFIRE_SECTOR_H
#define WILDFIRE_SECTOR_H
#include <ostream>
#include "HexCoord.h"

class WildfireSector {
public:
    enum class Terrain{ Forest, DenseForest, Grass, Rock, Mountain, Lake, Cabin};
    WildfireSector(const HexCoord& position, Terrain terrain);
    void ignite();
    void addHeat(int amount);
    void advanceFire();
    void douse(int liters);
    void soak(int steps);
    bool applyRetardant();
    int heatOutput(int humidityPercent) const;
    bool isLost() const;
    bool isBurning() const;
    bool isLake() const;
    bool isCabin() const;
    bool isBurnable() const;
    bool isFlyable() const;
    const HexCoord& position() const;
    friend std::ostream& operator<<(std::ostream& os, const WildfireSector& sector);
private:
    enum class State { Intact, Burning, Burned};
    bool canIgnite() const;
    int ignitionThreshold() const;
    int growthPerStep() const;
    HexCoord position_;
    Terrain terrain_;
    State state_ = State::Intact;
    int heat_ = 0;
    int intensity_ = 0;
    int wetSteps_ = 0;
    bool hasRetardant_ = false;
};
#endif
