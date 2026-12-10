#include <charconv>
#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <vector>
#include "CarReader.h"
#include "CarReaderFactory.h"
#include "Config.h"
#include "Dispatcher.h"
#include "Exceptions.h"
#include "Logger.h"
#include "LoggerFactory.h"
#include "SelfTest.h"
#include "Simulation.h"
#include "StationFactory.h"
#include "Stats.h"

namespace {

std::size_t readServeEvery(const Config& config, const Logger& logger) {
    const std::optional<std::string> text = config["serve.every"];
    if (!text.has_value()) {
        logger.info("serve.every is missing, serving every 5 cars");
        return 5;
    }
    std::size_t value = 0;
    const auto [stop, error] = std::from_chars(text->data(), text->data() + text->size(), value);
    if (text->empty() || error != std::errc() || stop != text->data() + text->size() || value == 0) {
        throw ConfigException("serve.every = " + *text + ": expected a whole number of at least 1");
    }
    return value;
}

int run(const Config& config) {
    // ConfigException is not caught anywhere below: a bad config stops the program
    const LoggerFactory loggers = LoggerFactory::fromConfig(config);
    const Logger logger = loggers.create("Main");
    logger.trace("config loaded from " + config.getSource());

    Stats stats;
    const StationFactory stationFactory(stats, loggers);
    std::vector<std::unique_ptr<CarStation>> stations = stationFactory.createAll(config);
    const std::size_t serveEvery = readServeEvery(config, logger);

    std::unique_ptr<CarReader> reader;
    try {
        reader = CarReaderFactory::fromConfig(config, loggers);
    } catch (const std::filesystem::filesystem_error& e) {
        logger.error("input file '" + e.path1().string() + "' cannot be read (" + e.code().message() + ")");
        return 1;
    }

    Dispatcher dispatcher(std::move(stations), serveEvery, loggers.create("Dispatcher"));
    Simulation simulation(std::move(reader), dispatcher, stats, loggers.create("Simulation"));
    simulation.run();

    std::cout << stats.toJson() << '\n';
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        return runSelfTest();
    }
    const std::string configPath = argv[1];

    std::optional<Config> config;
    try {
        config.emplace(Config::load(configPath));
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "[ERROR] Main: config file '" << configPath << "' not found (" << e.code().message() << ")\n";
        return 1;
    }
    return run(*config);
}
