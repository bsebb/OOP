#include "PatternFormatter.h"

#include "Clock.h"

PatternFormatter::PatternFormatter(const std::string& linePattern) : pattern(linePattern) {}

std::string PatternFormatter::format(LogLevel level, const std::string& loggerName,
                                     const std::string& message) const {
    // One pass over the pattern. The message is appended, never scanned,
    // so "%n" inside a message stays "%n".
    std::string out;
    out.reserve(pattern.size() + message.size() + 16);
    for (std::size_t i = 0; i < pattern.size(); i++) {
        if (pattern[i] != '%' || i + 1 == pattern.size()) {
            out += pattern[i];
            continue;
        }
        const char token = pattern[++i];
        switch (token) {
            case 't': out += currentTime(); break;
            case 'l': out += levelToString(level); break;
            case 'n': out += loggerName; break;
            case 'm': out += message; break;
            case '%': out += '%'; break;
            default:  out += '%'; out += token; break; // unknown token, keep it as written
        }
    }
    return out;
}

const std::string& PatternFormatter::getPattern() const {
    return pattern;
}
