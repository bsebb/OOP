#include "Car.h"

#include <stdexcept>

Car::Car(long long carId, CarType carType, Passengers carPassengers, bool dining, long long carConsumption)
    : carIdValue(carId), typeValue(carType), passengersValue(carPassengers),
      diningValue(dining), consumptionValue(carConsumption) {
    // the readers reject these first; reaching here means a programming error
    if (carId <= 0) {
        throw std::invalid_argument("Car: id must be positive, got " + std::to_string(carId));
    }
    if (carConsumption < 0) {
        throw std::invalid_argument("Car: consumption must not be negative, got " + std::to_string(carConsumption));
    }
}

long long Car::id() const { return carIdValue; }
CarType Car::type() const { return typeValue; }
Passengers Car::passengers() const { return passengersValue; }
bool Car::isDining() const { return diningValue; }
long long Car::consumption() const { return consumptionValue; }

std::string Car::describe() const {
    return "car " + std::to_string(carIdValue) + " (" + toString(typeValue) + " " + toString(passengersValue) +
           ", " + (diningValue ? "dining" : "not dining") + ", consumption " + std::to_string(consumptionValue) + ")";
}
