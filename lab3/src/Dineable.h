#pragma once

#include <string>
#include "Car.h"

// A restaurant. A station has one, or NoDining in its place.
class Dineable {
public:
    virtual ~Dineable() = default;

    virtual bool accepts(Passengers passengers) const = 0;
    virtual void serveDinner(const Car& car) = 0;

    // The config word: "PEOPLE", "ROBOTS" or "NONE".
    virtual std::string describe() const = 0;
};
