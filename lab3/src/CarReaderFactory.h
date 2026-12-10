#pragma once

#include <memory>
#include "CarReader.h"
#include "Config.h"
#include "LoggerFactory.h"

// Picks the reader once, from the extension of the input key.
// After this call the program only holds a CarReader.
class CarReaderFactory final {
public:
    // Throws ConfigException if input is missing or has an unknown extension,
    // std::filesystem::filesystem_error if the file cannot be opened.
    static std::unique_ptr<CarReader> fromConfig(const Config& config, const LoggerFactory& loggers);
};
