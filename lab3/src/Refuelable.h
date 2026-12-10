#pragma once

#include <string>
#include "Car.h"

// A fueling service. Every station has exactly one.
class Refuelable {
public:
    virtual ~Refuelable() = default;

    virtual bool accepts(CarType type) const = 0;
    virtual void refuel(const Car& car) = 0;

    // The config word: "ELECTRIC" or "GAS".
    virtual std::string describe() const = 0;
};
