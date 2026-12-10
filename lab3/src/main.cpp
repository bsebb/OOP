#include <filesystem>
#include <iostream>
#include <memory>
#include "CarReader.h"
#include "CarReaderFactory.h"
#include "Config.h"
#include "Exceptions.h"
#include "Logger.h"
#include "LoggerFactory.h"
#include "SelfTest.h"
#include "StationFactory.h"
#include "Stats.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        return runSelfTest();
    }
    const std::string configPath = argv[1];

    std::optional<Config> loaded;
    try {
        loaded.emplace(Config::load(configPath));
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "[ERROR] Main: config file '" << configPath << "' not found (" << e.code().message() << ")\n";
        return 1;
    }
    const Config& config = *loaded;

    const LoggerFactory loggers = LoggerFactory::fromConfig(config);
    const Logger logger = loggers.create("Main");
    Stats stats;
    const StationFactory stationFactory(stats, loggers);
    const std::vector<std::unique_ptr<CarStation>> stations = stationFactory.createAll(config);

    const std::unique_ptr<CarReader> reader = CarReaderFactory::fromConfig(config, loggers);

    int valid = 0, rejected = 0;
    while (reader->hasNext()) {
        try {
            const Car car = reader->next();
            logger.info(car.describe());
            valid++;
        } catch (const InvalidCarException& e) {
            logger.error(std::string("Car rejected: ") + e.what());
            rejected++;
        }
    }
    logger.info("valid " + std::to_string(valid) + ", rejected " + std::to_string(rejected));
    return 0;
}
