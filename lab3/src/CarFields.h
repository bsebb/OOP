#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include "CarType.h"
#include "Passengers.h"

// Field-by-field validation shared by both readers. Every function either
// returns a clean value or throws InvalidCarException with the reason.
namespace carfields {

// Empty when the text is not a positive whole number. Used to name the car
// in an error message even when another field is broken.
std::optional<long long> tryId(const std::string& text);

long long parseId(const std::string& text, std::size_t record);
CarType parseType(long long id, std::size_t record, const std::string& text);
Passengers parsePassengers(long long id, std::size_t record, const std::string& text);
bool parseDining(long long id, std::size_t record, const std::string& text);
long long parseConsumption(long long id, std::size_t record, const std::string& text);

} // namespace carfields
