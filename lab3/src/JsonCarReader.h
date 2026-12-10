#pragma once

#include <cstddef>
#include <map>
#include <string>
#include "CarReader.h"
#include "Logger.h"

// cars.json: an array of flat objects, for example
// {"id": 1, "type": "GAS", "passengers": "PEOPLE", "isDining": true, "consumption": 39}
// Parsed by hand: strings, numbers, true, false and null are enough here.
class JsonCarReader final : public CarReader {
public:
    // Throws std::filesystem::filesystem_error when the file cannot be opened.
    JsonCarReader(const std::string& filePath, Logger readerLogger);

    bool hasNext() override;
    Car next() override;
    std::string describe() const override;

    enum class Kind { STRING, NUMBER, BOOLEAN, NUL };
    struct Value {
        Kind kind;
        std::string text; // string contents, number as written, "true"/"false", "null"
    };

private:
    void skipSpaceAndCommas();
    std::map<std::string, Value> readObject(); // throws InvalidCarException on bad syntax
    std::string readString();                  // throws std::runtime_error on bad syntax (local only)
    Value readValue();
    void resyncAfterObject();

    const std::string path;
    const Logger logger;
    std::string text;
    std::size_t pos = 0;
    std::size_t record = 0;
};
