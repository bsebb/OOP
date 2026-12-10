#include "GasStation.h"

#include <stdexcept>

GasStation::GasStation(Stats& sharedStats, Logger serviceLogger) : stats(sharedStats), logger(std::move(serviceLogger)) {}

bool GasStation::accepts(CarType type) const {
    return type == CarType::GAS;
}

void GasStation::refuel(const Car& car) {
    if (!accepts(car.type())) {
        // the station checked canServe before queueing, so this is a bug, not bad input
        throw std::logic_error("GasStation cannot refuel " + car.describe());
    }
    logger.info("Refueling gas car " + std::to_string(car.id()) + " (consumption " + std::to_string(car.consumption()) + ")");
    stats.recordRefuel(car);
}

std::string GasStation::describe() const {
    return "GAS";
}
