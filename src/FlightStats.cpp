#include "FlightStats.h"
#include <iomanip>

void FlightStats::recordFlight(int sectors) {
    sectorsFlown_ += sectors;
}

void FlightStats::recordFuel(int burned) {
    fuelBurned_ += burned;
}

void FlightStats::recordDrop(int liters) {
    litersDropped_ += liters;
}

void FlightStats::recordSortie() {
    ++sorties_;
}

int FlightStats::litersDropped() const {
    return litersDropped_;
}

std::ostream& operator<<(std::ostream& os, const FlightStats& stats) {
    os << std::right << std::setw(9) << stats.sectorsFlown_
       << std::setw(9) << stats.sorties_
       << std::setw(9) << stats.litersDropped_
       << std::setw(7) << stats.fuelBurned_;
    return os;
}