#pragma once

#include <optional>
#include <string>

enum class CarType { ELECTRIC, GAS };

inline std::string toString(CarType type) {
    return type == CarType::ELECTRIC ? "ELECTRIC" : "GAS";
}

inline std::optional<CarType> parseCarType(const std::string& text) {
    if (text == "ELECTRIC") return CarType::ELECTRIC;
    if (text == "GAS")      return CarType::GAS;
    return std::nullopt;
}
