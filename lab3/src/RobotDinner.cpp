#include "RobotDinner.h"

#include <stdexcept>

RobotDinner::RobotDinner(Stats& sharedStats, Logger serviceLogger) : stats(sharedStats), logger(std::move(serviceLogger)) {}

bool RobotDinner::accepts(Passengers passengers) const {
    return passengers == Passengers::ROBOTS;
}

void RobotDinner::serveDinner(const Car& car) {
    if (!accepts(car.passengers())) {
        throw std::logic_error("RobotDinner cannot serve " + car.describe());
    }
    logger.info("Serving dinner to robots in car " + std::to_string(car.id()));
    stats.recordDinner(car);
}

std::string RobotDinner::describe() const {
    return "ROBOTS";
}
