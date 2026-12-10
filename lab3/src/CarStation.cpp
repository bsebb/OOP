#include "CarStation.h"

#include <stdexcept>

CarStation::CarStation(const std::string& stationName, std::unique_ptr<Queue<Car>> carQueue,
                       std::unique_ptr<Refuelable> fuelService, std::unique_ptr<Dineable> diningService,
                       Logger stationLogger)
    : name(stationName), queue(std::move(carQueue)), fuel(std::move(fuelService)),
      dining(std::move(diningService)), logger(std::move(stationLogger)) {
    // checked once here, so no method below ever has to ask "is there a ...?"
    if (!queue || !fuel || !dining) {
        throw std::invalid_argument("CarStation " + stationName + " needs a queue, a fuel service and a restaurant "
                                    "(NoDining when there is none)");
    }
}

bool CarStation::canServe(const Car& car) const {
    return fuel->accepts(car.type()) && (!car.isDining() || dining->accepts(car.passengers()));
}

bool CarStation::isFull() const {
    return queue->isFull();
}

void CarStation::addCar(const Car& car) {
    queue->enqueue(car);
    logger.trace("car " + std::to_string(car.id()) + " added to " + name + "'s queue (" +
                 std::to_string(queue->size()) + " waiting)");
}

std::size_t CarStation::serveCars() {
    std::size_t served = 0;
    std::string ids;
    while (!queue->isEmpty()) {
        const Car car = queue->dequeue();
        if (car.isDining()) {
            dining->serveDinner(car);
        }
        fuel->refuel(car);
        ids += (served == 0 ? "" : ", ") + std::to_string(car.id());
        served++;
    }
    if (served > 0) {
        logger.info("served " + std::to_string(served) + " car" + (served == 1 ? "" : "s") + ": " + ids);
    } else {
        logger.trace("no cars waiting");
    }
    return served;
}

const std::string& CarStation::getName() const {
    return name;
}

std::size_t CarStation::waiting() const {
    return queue->size();
}

std::string CarStation::describe() const {
    return "fuel=" + fuel->describe() + " restaurant=" + dining->describe() + " queue=" + queue->describe();
}
