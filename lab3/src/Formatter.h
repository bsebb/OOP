#pragma once

#include <string>
#include "LogLevel.h"

// Turns one log event into the finished line. The logger does not care
// whether that line is a pattern or a JSON object.
class Formatter {
public:
    virtual ~Formatter() = default;

    virtual std::string format(LogLevel level, const std::string& loggerName,
                               const std::string& message) const = 0;
};
