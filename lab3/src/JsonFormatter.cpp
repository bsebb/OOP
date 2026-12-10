#include "JsonFormatter.h"

#include <cstdio>
#include "Clock.h"

std::string JsonFormatter::escape(const std::string& text) {
    std::string out;
    out.reserve(text.size() + 8);
    for (const char c : text) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buffer[8];
                    std::snprintf(buffer, sizeof(buffer), "\\u%04x", static_cast<unsigned char>(c));
                    out += buffer;
                } else {
                    out += c; // UTF-8 bytes pass through unchanged
                }
        }
    }
    return out;
}

std::string JsonFormatter::format(LogLevel level, const std::string& loggerName,
                                  const std::string& message) const {
    return "{\"time\":\"" + currentTime() +
           "\",\"level\":\"" + levelToString(level) +
           "\",\"logger\":\"" + escape(loggerName) +
           "\",\"message\":\"" + escape(message) + "\"}";
}
