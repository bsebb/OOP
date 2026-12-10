#include "ElectricStation.h"

#include <stdexcept>

ElectricStation::ElectricStation(Stats& sharedStats, Logger serviceLogger) : stats(sharedStats), logger(std::move(serviceLogger)) {}

bool ElectricStation::accepts(CarType type) const {
    return type == CarType::ELECTRIC;
}

void ElectricStation::refuel(const Car& car) {
    if (!accepts(car.type())) {
        // the station checked canServe before queueing, so this is a bug, not bad input
        throw std::logic_error("ElectricStation cannot refuel " + car.describe());
    }
    logger.info("Refueling electric car " + std::to_string(car.id()) + " (consumption " + std::to_string(car.consumption()) + ")");
    stats.recordRefuel(car);
}

std::string ElectricStation::describe() const {
    return "ELECTRIC";
}
