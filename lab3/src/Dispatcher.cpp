#include "Dispatcher.h"

#include <stdexcept>
#include "Exceptions.h"

Dispatcher::Dispatcher(std::vector<std::unique_ptr<CarStation>> stationList, std::size_t everyNCars,
                       Logger dispatcherLogger)
    : stations(std::move(stationList)), serveEvery(everyNCars), logger(std::move(dispatcherLogger)) {
    if (serveEvery == 0) {
        throw std::invalid_argument("Dispatcher: serveEvery must be at least 1");
    }
}

void Dispatcher::dispatch(const Car& car) {
    arrived++;
    const std::string carName = "car " + std::to_string(car.id());

    std::size_t fullButSuitable = 0;
    bool placed = false;
    for (const std::unique_ptr<CarStation>& station : stations) {
        if (!station->canServe(car)) {
            continue;
        }
        if (station->isFull()) {
            logger.warn("station " + station->getName() + " is full (" + std::to_string(station->waiting()) +
                        " waiting), " + carName + " tries the next one");
            fullButSuitable++;
            continue;
        }
        station->addCar(car);
        placed = true;
        break;
    }

    // the serving round counts every valid car that arrived, placed or not
    if (arrived % serveEvery == 0) {
        serveAll(std::to_string(arrived) + " cars arrived");
    }

    if (!placed) {
        std::string why;
        if (fullButSuitable > 0) {
            why = std::to_string(fullButSuitable) + " station(s) could serve it but were full";
        } else {
            why = "no station has " + toString(car.type()) + " fuel" +
                  (car.isDining() ? " with a " + toString(car.passengers()) + " restaurant" : "");
        }
        throw NoStationException(car.id(), why);
    }
}

void Dispatcher::finish() {
    serveAll("end of input, " + std::to_string(arrived) + " cars arrived");
}

void Dispatcher::serveAll(const std::string& reason) {
    logger.trace("serving round: " + reason);
    for (const std::unique_ptr<CarStation>& station : stations) {
        station->serveCars();
    }
}
