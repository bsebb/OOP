#pragma once

#include <memory>
#include <string>
#include <vector>
#include "CarStation.h"
#include "Config.h"
#include "Logger.h"
#include "LoggerFactory.h"
#include "Stats.h"

// The only place where concrete stations, services and queues are named.
// A line looks like:  station.north = ELECTRIC PEOPLE circular 8
//                     name            fuel     food   queue    capacity
class StationFactory final {
public:
    StationFactory(Stats& sharedStats, const LoggerFactory& loggerFactory);

    // Throws ConfigException for an unknown fuel, restaurant or queue word,
    // a missing or bad capacity, or the wrong number of words.
    std::unique_ptr<CarStation> create(const std::string& name, const std::string& spec) const;

    // Builds every station.* line in file order. A broken line is logged
    // (ERROR) and skipped; if no line at all is usable, throws ConfigException.
    std::vector<std::unique_ptr<CarStation>> createAll(const Config& config) const;

private:
    Stats& stats;
    const LoggerFactory& loggers;
    const Logger logger;
};
