#include "StationFactory.h"

#include <charconv>
#include <optional>
#include <sstream>
#include "ArrayQueue.h"
#include "CircularQueue.h"
#include "ElectricStation.h"
#include "Exceptions.h"
#include "GasStation.h"
#include "LinkedQueue.h"
#include "NoDining.h"
#include "PeopleDinner.h"
#include "RobotDinner.h"

namespace {

const std::string PREFIX = "station.";
constexpr std::size_t DEFAULT_ARRAY_START = 8;

std::optional<std::size_t> parseCapacity(const std::string& text) {
    std::size_t value = 0;
    const auto [stop, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (text.empty() || error != std::errc() || stop != text.data() + text.size()) {
        return std::nullopt;
    }
    return value;
}

} // namespace

StationFactory::StationFactory(Stats& sharedStats, const LoggerFactory& loggerFactory)
    : stats(sharedStats), loggers(loggerFactory), logger(loggerFactory.create("StationFactory")) {}

std::unique_ptr<CarStation> StationFactory::create(const std::string& name, const std::string& spec) const {
    const std::string where = PREFIX + name + " = " + spec + ": ";
    if (name.empty()) {
        throw ConfigException(where + "the station has no name");
    }

    std::vector<std::string> words;
    std::istringstream split(spec);
    for (std::string word; split >> word;) {
        words.push_back(word);
    }
    if (words.size() < 3 || words.size() > 4) {
        throw ConfigException(where + "expected 'FUEL RESTAURANT QUEUE [CAPACITY]', got " +
                              std::to_string(words.size()) + " word(s)");
    }
    const std::string& fuelWord = words[0];
    const std::string& foodWord = words[1];
    const std::string& queueWord = words[2];

    std::optional<std::size_t> capacity;
    if (words.size() == 4) {
        capacity = parseCapacity(words[3]);
        if (!capacity.has_value()) {
            throw ConfigException(where + "capacity '" + words[3] + "' is not a whole number");
        }
    }

    // check every word before building anything
    if (fuelWord != "ELECTRIC" && fuelWord != "GAS") {
        throw ConfigException(where + "unknown fuel '" + fuelWord + "' (expected ELECTRIC or GAS)");
    }
    if (foodWord != "PEOPLE" && foodWord != "ROBOTS" && foodWord != "NONE") {
        throw ConfigException(where + "unknown restaurant '" + foodWord + "' (expected PEOPLE, ROBOTS or NONE)");
    }

    std::unique_ptr<Queue<Car>> queue;
    if (queueWord == "circular") {
        if (!capacity.has_value() || *capacity == 0) {
            throw ConfigException(where + "a circular queue needs a capacity of at least 1");
        }
        queue = std::make_unique<CircularQueue<Car>>(*capacity);
    } else if (queueWord == "linked") {
        if (capacity.has_value() && *capacity != 0) {
            logger.trace(PREFIX + name + ": capacity " + words[3] + " ignored, a linked queue has no limit");
        }
        queue = std::make_unique<LinkedQueue<Car>>();
    } else if (queueWord == "array") {
        if (capacity.has_value() && *capacity == 0) {
            throw ConfigException(where + "an array queue needs a starting size of at least 1");
        }
        queue = std::make_unique<ArrayQueue<Car>>(capacity.value_or(DEFAULT_ARRAY_START));
    } else {
        throw ConfigException(where + "unknown queue type '" + queueWord + "' (expected circular, linked or array)");
    }

    std::unique_ptr<Refuelable> fuel;
    if (fuelWord == "ELECTRIC") {
        fuel = std::make_unique<ElectricStation>(stats, loggers.create(name + "/ElectricStation"));
    } else {
        fuel = std::make_unique<GasStation>(stats, loggers.create(name + "/GasStation"));
    }

    std::unique_ptr<Dineable> dining;
    if (foodWord == "PEOPLE") {
        dining = std::make_unique<PeopleDinner>(stats, loggers.create(name + "/PeopleDinner"));
    } else if (foodWord == "ROBOTS") {
        dining = std::make_unique<RobotDinner>(stats, loggers.create(name + "/RobotDinner"));
    } else {
        dining = std::make_unique<NoDining>();
    }

    auto station = std::make_unique<CarStation>(name, std::move(queue), std::move(fuel), std::move(dining),
                                                loggers.create("Station " + name));
    logger.info("station " + name + " built: " + station->describe());
    return station;
}

std::vector<std::unique_ptr<CarStation>> StationFactory::createAll(const Config& config) const {
    std::vector<std::unique_ptr<CarStation>> stations;
    const std::vector<Config::Entry> lines = config.withPrefix(PREFIX);
    for (const auto& [key, spec] : lines) {
        try {
            stations.push_back(create(key.substr(PREFIX.size()), spec));
        } catch (const ConfigException& e) {
            // one bad station should not hide the good ones; the line is skipped and logged
            logger.error(std::string("broken station line skipped, ") + e.what());
        }
    }
    if (stations.empty()) {
        const std::string message = "no usable station.* line in " + config.getSource() + " (" +
                                    std::to_string(lines.size()) + " found, all broken)";
        logger.error(message);
        throw ConfigException(message);
    }
    logger.info(std::to_string(stations.size()) + " of " + std::to_string(lines.size()) + " station(s) ready");
    return stations;
}
