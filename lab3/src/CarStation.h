#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include "Car.h"
#include "Dineable.h"
#include "Logger.h"
#include "Queue.h"
#include "Refuelable.h"

// A station knows its parts only through their interfaces. It does not
// know if its queue is circular or linked, or if its restaurant is real.
class CarStation final {
public:
    CarStation(const std::string& stationName, std::unique_ptr<Queue<Car>> carQueue,
               std::unique_ptr<Refuelable> fuelService, std::unique_ptr<Dineable> diningService,
               Logger stationLogger);

    // Right fuel, and if the car dines, a restaurant for its passengers.
    bool canServe(const Car& car) const;
    bool isFull() const;

    // Throws QueueFullException if the queue is bounded and full.
    void addCar(const Car& car);

    // Empties the queue: dinner first if wanted, then fuel. Returns how many cars were served.
    std::size_t serveCars();

    const std::string& getName() const;
    std::size_t waiting() const;
    std::string describe() const; // "fuel=ELECTRIC restaurant=PEOPLE queue=circular(8)"

private:
    const std::string name;
    const std::unique_ptr<Queue<Car>> queue;
    const std::unique_ptr<Refuelable> fuel;
    const std::unique_ptr<Dineable> dining;
    const Logger logger;
};
