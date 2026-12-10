#include "CarReaderFactory.h"

#include "Exceptions.h"
#include "JsonCarReader.h"
#include "LinesCarReader.h"

namespace {
bool endsWith(const std::string& text, const std::string& suffix) {
    return text.size() >= suffix.size() && text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
}
} // namespace

std::unique_ptr<CarReader> CarReaderFactory::fromConfig(const Config& config, const LoggerFactory& loggers) {
    const std::optional<std::string> input = config["input"];
    if (!input.has_value() || input->empty()) {
        throw ConfigException("input is missing, it should name the car file (cars.txt or cars.json)");
    }
    if (endsWith(*input, ".txt")) {
        return std::make_unique<LinesCarReader>(*input, loggers.create("LinesCarReader"));
    }
    if (endsWith(*input, ".json")) {
        return std::make_unique<JsonCarReader>(*input, loggers.create("JsonCarReader"));
    }
    throw ConfigException("input = " + *input + ": unknown file type (expected .txt or .json)");
}
