#pragma once

#include <cstddef>
#include <memory>
#include <vector>
#include "Car.h"
#include "CarStation.h"
#include "Logger.h"

// Sends each car to the first station, in config order, that can serve it
// and is not full. Every serveEvery cars it lets all stations serve.
class Dispatcher final {
public:
    Dispatcher(std::vector<std::unique_ptr<CarStation>> stationList, std::size_t everyNCars, Logger dispatcherLogger);

    // Throws NoStationException when no station takes the car.
    void dispatch(const Car& car);

    // End of input: serve the cars still waiting.
    void finish();

private:
    void serveAll(const std::string& reason);

    const std::vector<std::unique_ptr<CarStation>> stations;
    const std::size_t serveEvery;
    const Logger logger;
    std::size_t arrived = 0;
};
