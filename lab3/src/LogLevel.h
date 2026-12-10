#pragma once

#include <optional>
#include <string>

enum class LogLevel {
    TRACE = 0,
    INFO  = 1,
    WARN  = 2,
    ERROR = 3
};

std::string levelToString(LogLevel level);

// Accepts TRACE, INFO, WARN, ERROR in any letter case. Anything else is empty,
// and the caller decides how bad that is.
std::optional<LogLevel> parseLogLevel(const std::string& text);
