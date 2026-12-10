#include "LinesCarReader.h"

#include <cerrno>
#include <filesystem>
#include <system_error>
#include "CarFields.h"
#include "CarLine.h"
#include "Exceptions.h"

namespace {
constexpr std::size_t FIELD_COUNT = 5;
}

LinesCarReader::LinesCarReader(const std::string& filePath, Logger readerLogger)
    : path(filePath), logger(std::move(readerLogger)), input(filePath) {
    if (!input.is_open()) {
        throw std::filesystem::filesystem_error("cannot open car file", filePath,
                                                std::error_code(errno != 0 ? errno : ENOENT, std::generic_category()));
    }
    logger.trace("reading cars line by line from " + filePath);
}

bool LinesCarReader::hasNext() {
    input >> std::ws; // skip blank lines between cars
    return input.good() && input.peek() != std::ifstream::traits_type::eof();
}

Car LinesCarReader::next() {
    CarLine line;
    input >> line;
    record++;

    const std::vector<std::string>& w = line.words;
    if (w.size() != FIELD_COUNT) {
        const std::optional<long long> id = w.empty() ? std::nullopt : carfields::tryId(w[0]);
        throw InvalidCarException(id, record, "expected " + std::to_string(FIELD_COUNT) +
                                  " fields (id type passengers isDining consumption), got " +
                                  std::to_string(w.size()) + ": '" + line.text + "'");
    }

    const long long id = carfields::parseId(w[0], record);
    const CarType type = carfields::parseType(id, record, w[1]);
    const Passengers passengers = carfields::parsePassengers(id, record, w[2]);
    const bool dining = carfields::parseDining(id, record, w[3]);
    const long long consumption = carfields::parseConsumption(id, record, w[4]);

    Car car(id, type, passengers, dining, consumption);
    logger.trace(car.describe() + " read");
    return car;
}

std::string LinesCarReader::describe() const {
    return "lines reader (" + path + ")";
}
