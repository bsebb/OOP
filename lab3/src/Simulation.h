#pragma once

#include <memory>
#include "CarReader.h"
#include "Dispatcher.h"
#include "Logger.h"
#include "Stats.h"

// The read loop. This is the one place where a bad car or an unplaceable
// car is caught: logged, counted, and the loop moves on to the next record.
class Simulation final {
public:
    Simulation(std::unique_ptr<CarReader> carReader, Dispatcher& carDispatcher, Stats& sharedStats,
               Logger simulationLogger);

    void run();

private:
    const std::unique_ptr<CarReader> reader;
    Dispatcher& dispatcher;
    Stats& stats;
    const Logger logger;
};
