#pragma once

#include <optional>
#include <string>

enum class Passengers { PEOPLE, ROBOTS };

inline std::string toString(Passengers passengers) {
    return passengers == Passengers::PEOPLE ? "PEOPLE" : "ROBOTS";
}

inline std::optional<Passengers> parsePassengers(const std::string& text) {
    if (text == "PEOPLE") return Passengers::PEOPLE;
    if (text == "ROBOTS") return Passengers::ROBOTS;
    return std::nullopt;
}
