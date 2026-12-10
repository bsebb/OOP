#pragma once

#include <memory>
#include <string>
#include "Formatter.h"
#include "LogLevel.h"
#include "Sink.h"

// The logger only knows the Sink interface. Which write() runs is decided by
// whoever built the sink, not by this class.
class Logger final {
public:
    Logger(const std::string& loggerName, LogLevel threshold,
           std::shared_ptr<Formatter> formatter, std::shared_ptr<Sink> sink);

    void log(LogLevel msgLevel, const std::string& message) const;

    void trace(const std::string& message) const;
    void info(const std::string& message) const;
    void warn(const std::string& message) const;
    void error(const std::string& message) const;

    bool isEnabled(LogLevel msgLevel) const;
    const std::string& getName() const;

private:
    const std::string name;
    const LogLevel level;
    const std::shared_ptr<Formatter> formatter;
    const std::shared_ptr<Sink> sink;
};
