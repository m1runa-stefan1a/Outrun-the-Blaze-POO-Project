#ifndef FUEL_TANK_H
#define FUEL_TANK_H
#include <ostream>

class FuelTank {
public:
    explicit FuelTank(int capacity);
    void burn(int amount);
    void refuel();
    bool isEmpty() const;
    int remaining() const;
    friend std::ostream& operator<<(std::ostream& os, const FuelTank& tank);
private:
    int capacity_;
    int current_;
};
#endif