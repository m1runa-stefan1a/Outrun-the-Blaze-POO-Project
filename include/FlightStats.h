#ifndef FLIGHT_STATS_H
#define FLIGHT_STATS_H
#include <ostream>

class FlightStats {
public:
    void recordFlight(int sectors);
    void recordFuel(int burned);
    void recordDrop(int liters);
    void recordSortie();
    int litersDropped() const;
    friend std::ostream& operator<<(std::ostream& os, const FlightStats& stats);
private:
    int sectorsFlown_=0;
    int sorties_=0;
    int litersDropped_=0;
    int fuelBurned_=0;
};
#endif