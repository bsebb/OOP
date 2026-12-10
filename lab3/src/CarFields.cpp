#include "CarFields.h"

#include <charconv>
#include "Exceptions.h"

namespace carfields {

namespace {

// Whole-string integer parse: "12" works, "12x", "lots", "" and "1.5" do not.
std::optional<long long> wholeNumber(const std::string& text) {
    long long value = 0;
    const char* begin = text.data();
    const char* end = text.data() + text.size();
    const auto [stop, error] = std::from_chars(begin, end, value);
    if (text.empty() || error != std::errc() || stop != end) {
        return std::nullopt;
    }
    return value;
}

} // namespace

std::optional<long long> tryId(const std::string& text) {
    const std::optional<long long> value = wholeNumber(text);
    if (!value.has_value() || *value <= 0) {
        return std::nullopt;
    }
    return value;
}

long long parseId(const std::string& text, std::size_t record) {
    const std::optional<long long> id = tryId(text);
    if (!id.has_value()) {
        throw InvalidCarException(std::nullopt, record, "id '" + text + "' is not a positive whole number");
    }
    return *id;
}

CarType parseType(long long id, std::size_t record, const std::string& text) {
    const std::optional<CarType> type = parseCarType(text);
    if (!type.has_value()) {
        throw InvalidCarException(id, record, "unknown type " + text);
    }
    return *type;
}

Passengers parsePassengers(long long id, std::size_t record, const std::string& text) {
    if (text == "null") {
        throw InvalidCarException(id, record, "passengers is null");
    }
    const std::optional<Passengers> passengers = ::parsePassengers(text);
    if (!passengers.has_value()) {
        throw InvalidCarException(id, record, "unknown passengers " + text);
    }
    return *passengers;
}

bool parseDining(long long id, std::size_t record, const std::string& text) {
    if (text == "true") return true;
    if (text == "false") return false;
    throw InvalidCarException(id, record, "isDining must be true or false, got '" + text + "'");
}

long long parseConsumption(long long id, std::size_t record, const std::string& text) {
    const std::optional<long long> value = wholeNumber(text);
    if (!value.has_value()) {
        throw InvalidCarException(id, record, "consumption '" + text + "' is not a number");
    }
    if (*value < 0) {
        throw InvalidCarException(id, record, "negative consumption " + text);
    }
    return *value;
}

} // namespace carfields
