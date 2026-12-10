#include <filesystem>
#include <iostream>
#include "Config.h"
#include "Logger.h"
#include "LoggerFactory.h"

int main(int argc, char* argv[]) {
    const std::string configPath = argc > 1 ? argv[1] : "config.txt";

    std::optional<Config> loaded;
    try {
        loaded.emplace(Config::load(configPath));
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "[ERROR] Main: config file '" << configPath << "' not found (" << e.code().message() << ")\n";
        return 1;
    }
    const Config& config = *loaded;

    // a ConfigException from here is not caught: the program stops
    const LoggerFactory loggers = LoggerFactory::fromConfig(config);
    const Logger logger = loggers.create("Main");
    logger.trace("trace line");
    logger.info("Hello from " + configPath);
    logger.warn("a message with \"quotes\": and colons");
    logger.error("No station for car 7");
    return 0;
}
