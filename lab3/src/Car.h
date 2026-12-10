#pragma once

#include <string>
#include "CarType.h"
#include "Passengers.h"

// A parsed car. Immutable: everything is set once in the constructor and
// only read afterwards. The readers validate the text, the constructor
// guards the two rules that must hold for any Car (positive id, consumption >= 0).
class Car final {
public:
    Car(long long carId, CarType carType, Passengers carPassengers, bool dining, long long carConsumption);

    long long id() const;
    CarType type() const;
    Passengers passengers() const;
    bool isDining() const;
    long long consumption() const;

    // "car 7 (GAS ROBOTS, dining, consumption 12)"
    std::string describe() const;

private:
    long long carIdValue;
    CarType typeValue;
    Passengers passengersValue;
    bool diningValue;
    long long consumptionValue;
};
