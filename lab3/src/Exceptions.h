#pragma once

#include <stdexcept>
#include <string>

// Root of every error this program throws on purpose. Nothing catches it
// directly: every catch names the exact subtype it knows how to handle.
class StationError : public std::runtime_error {
public:
    explicit StationError(const std::string& message) : std::runtime_error(message) {}
};

// The configuration cannot be run as written. Not caught in main on purpose,
// a wrong config should stop the program loudly.
class ConfigException final : public StationError {
public:
    explicit ConfigException(const std::string& message) : StationError("config: " + message) {}
};
