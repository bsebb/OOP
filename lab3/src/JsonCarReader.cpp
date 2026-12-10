#include "JsonCarReader.h"

#include <cctype>
#include <cerrno>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>
#include "CarFields.h"
#include "Exceptions.h"

namespace {

// Thrown only inside this file while scanning one object, and turned into an
// InvalidCarException by readObject. It never leaves the reader.
class JsonSyntaxError final : public std::runtime_error {
public:
    explicit JsonSyntaxError(const std::string& message) : std::runtime_error(message) {}
};

const char* const FIELDS[] = {"id", "type", "passengers", "isDining", "consumption"};

std::string kindName(JsonCarReader::Kind kind) {
    switch (kind) {
        case JsonCarReader::Kind::STRING:  return "a string";
        case JsonCarReader::Kind::NUMBER:  return "a number";
        case JsonCarReader::Kind::BOOLEAN: return "a boolean";
        case JsonCarReader::Kind::NUL:     return "null";
    }
    return "unknown";
}

} // namespace

JsonCarReader::JsonCarReader(const std::string& filePath, Logger readerLogger)
    : path(filePath), logger(std::move(readerLogger)) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        throw std::filesystem::filesystem_error("cannot open car file", filePath,
                                                std::error_code(errno != 0 ? errno : ENOENT, std::generic_category()));
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    text = buffer.str();

    while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos]))) pos++;
    if (pos < text.size() && text[pos] == '[') {
        pos++; // a top-level array; plain one-object-per-line files work too
    }
    logger.trace("reading cars as JSON from " + filePath);
}

void JsonCarReader::skipSpaceAndCommas() {
    while (pos < text.size() && (std::isspace(static_cast<unsigned char>(text[pos])) || text[pos] == ',')) {
        pos++;
    }
}

bool JsonCarReader::hasNext() {
    skipSpaceAndCommas();
    return pos < text.size() && text[pos] != ']';
}

std::string JsonCarReader::readString() {
    if (pos >= text.size() || text[pos] != '"') {
        throw JsonSyntaxError("expected '\"' at offset " + std::to_string(pos));
    }
    pos++;
    std::string out;
    while (pos < text.size() && text[pos] != '"') {
        char c = text[pos++];
        if (c == '\\' && pos < text.size()) {
            const char e = text[pos++];
            switch (e) {
                case 'n': c = '\n'; break;
                case 't': c = '\t'; break;
                case 'r': c = '\r'; break;
                case 'b': c = '\b'; break;
                case 'f': c = '\f'; break;
                case 'u': c = '?'; pos = std::min(pos + 4, text.size()); break; // not needed for car data
                default:  c = e; break;                                         // \" \\ \/
            }
        }
        out += c;
    }
    if (pos >= text.size()) {
        throw JsonSyntaxError("unterminated string");
    }
    pos++; // closing quote
    return out;
}

JsonCarReader::Value JsonCarReader::readValue() {
    if (pos >= text.size()) {
        throw JsonSyntaxError("value missing at end of file");
    }
    const char c = text[pos];
    if (c == '"') {
        return {Kind::STRING, readString()};
    }
    if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) {
        const std::size_t start = pos++;
        while (pos < text.size() && (std::isdigit(static_cast<unsigned char>(text[pos])) ||
                                     text[pos] == '.' || text[pos] == 'e' || text[pos] == 'E' ||
                                     text[pos] == '+' || text[pos] == '-')) {
            pos++;
        }
        return {Kind::NUMBER, text.substr(start, pos - start)};
    }
    for (const char* word : {"true", "false", "null"}) {
        const std::string literal(word);
        if (text.compare(pos, literal.size(), literal) == 0) {
            pos += literal.size();
            return {literal == "null" ? Kind::NUL : Kind::BOOLEAN, literal};
        }
    }
    if (c == '{' || c == '[') {
        throw JsonSyntaxError("nested objects and arrays are not part of a car");
    }
    throw JsonSyntaxError(std::string("unexpected character '") + c + "' at offset " + std::to_string(pos));
}

void JsonCarReader::resyncAfterObject() {
    const std::size_t close = text.find('}', pos);
    pos = close == std::string::npos ? text.size() : close + 1;
}

std::map<std::string, JsonCarReader::Value> JsonCarReader::readObject() {
    std::map<std::string, Value> fields;
    try {
        if (text[pos] != '{') {
            throw JsonSyntaxError(std::string("expected '{' but found '") + text[pos] + "'");
        }
        pos++;
        auto skipSpace = [this] {
            while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos]))) pos++;
        };
        skipSpace();
        if (pos < text.size() && text[pos] == '}') {
            pos++;
            return fields;
        }
        while (true) {
            skipSpace();
            const std::string key = readString();
            skipSpace();
            if (pos >= text.size() || text[pos] != ':') {
                throw JsonSyntaxError("expected ':' after \"" + key + "\"");
            }
            pos++;
            skipSpace();
            const Value value = readValue();
            if (!fields.emplace(key, value).second) {
                throw JsonSyntaxError("field \"" + key + "\" appears twice");
            }
            skipSpace();
            if (pos < text.size() && text[pos] == ',') {
                pos++;
                continue;
            }
            if (pos < text.size() && text[pos] == '}') {
                pos++;
                return fields;
            }
            throw JsonSyntaxError("expected ',' or '}' after \"" + key + "\"");
        }
    } catch (const JsonSyntaxError& e) {
        resyncAfterObject();
        throw InvalidCarException(std::nullopt, record, std::string("malformed JSON, ") + e.what());
    }
}

Car JsonCarReader::next() {
    record++;
    const std::map<std::string, Value> fields = readObject();

    // name the car in every later message, if its id is readable
    std::optional<long long> id;
    const auto idField = fields.find("id");
    if (idField != fields.end() && idField->second.kind == Kind::NUMBER) {
        id = carfields::tryId(idField->second.text);
    }

    for (const auto& [key, value] : fields) {
        bool known = false;
        for (const char* name : FIELDS) {
            known = known || key == name;
        }
        if (!known) {
            throw InvalidCarException(id, record, "unexpected field '" + key + "'");
        }
    }
    for (const char* name : FIELDS) {
        if (fields.find(name) == fields.end()) {
            throw InvalidCarException(id, record, std::string("missing field '") + name + "'");
        }
    }

    const Value& idValue = fields.at("id");
    if (idValue.kind != Kind::NUMBER) {
        throw InvalidCarException(std::nullopt, record, "id must be a number, got " + kindName(idValue.kind));
    }
    const long long carId = carfields::parseId(idValue.text, record);

    const Value& type = fields.at("type");
    if (type.kind != Kind::STRING) {
        throw InvalidCarException(carId, record, "type must be a string, got " + kindName(type.kind));
    }
    const Value& passengers = fields.at("passengers");
    if (passengers.kind == Kind::NUL) {
        throw InvalidCarException(carId, record, "passengers is null");
    }
    if (passengers.kind != Kind::STRING) {
        throw InvalidCarException(carId, record, "passengers must be a string, got " + kindName(passengers.kind));
    }
    const Value& dining = fields.at("isDining");
    if (dining.kind != Kind::BOOLEAN) {
        throw InvalidCarException(carId, record, "isDining must be true or false, got " + kindName(dining.kind));
    }
    const Value& consumption = fields.at("consumption");
    if (consumption.kind != Kind::NUMBER) {
        throw InvalidCarException(carId, record, "consumption '" + consumption.text + "' is not a number");
    }

    Car car(carId,
            carfields::parseType(carId, record, type.text),
            carfields::parsePassengers(carId, record, passengers.text),
            carfields::parseDining(carId, record, dining.text),
            carfields::parseConsumption(carId, record, consumption.text));
    logger.trace(car.describe() + " read");
    return car;
}

std::string JsonCarReader::describe() const {
    return "JSON reader (" + path + ")";
}
