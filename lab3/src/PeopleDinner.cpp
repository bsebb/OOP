#include "PeopleDinner.h"

#include <stdexcept>

PeopleDinner::PeopleDinner(Stats& sharedStats, Logger serviceLogger) : stats(sharedStats), logger(std::move(serviceLogger)) {}

bool PeopleDinner::accepts(Passengers passengers) const {
    return passengers == Passengers::PEOPLE;
}

void PeopleDinner::serveDinner(const Car& car) {
    if (!accepts(car.passengers())) {
        throw std::logic_error("PeopleDinner cannot serve " + car.describe());
    }
    logger.info("Serving dinner to people in car " + std::to_string(car.id()));
    stats.recordDinner(car);
}

std::string PeopleDinner::describe() const {
    return "PEOPLE";
}
