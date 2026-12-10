#pragma once

#include <cstddef>
#include <fstream>
#include <string>
#include "CarReader.h"
#include "Logger.h"

// cars.txt: one car per line, "id TYPE PASSENGERS isDining consumption".
class LinesCarReader final : public CarReader {
public:
    // Throws std::filesystem::filesystem_error when the file cannot be opened.
    LinesCarReader(const std::string& filePath, Logger readerLogger);

    bool hasNext() override;
    Car next() override;
    std::string describe() const override;

private:
    const std::string path;
    const Logger logger;
    std::ifstream input;
    std::size_t record = 0;
};
