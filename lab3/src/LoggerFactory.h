#pragma once

#include <memory>
#include <string>
#include "Config.h"
#include "Formatter.h"
#include "LogLevel.h"
#include "Logger.h"
#include "Sink.h"

// One of the two places where concrete logging classes are chosen.
// Reads log.level, log.sinks, log.file, log.format, log.pattern (and the
// optional log.async) once, builds one formatter and one sink, and every
// logger it creates shares them.
class LoggerFactory final {
public:
    // Throws ConfigException for an unknown sink, level, format or async value.
    static LoggerFactory fromConfig(const Config& config);

    LoggerFactory(LogLevel threshold, std::shared_ptr<Formatter> formatter, std::shared_ptr<Sink> sink);

    Logger create(const std::string& name) const;

    LogLevel getLevel() const;

    static const std::string DEFAULT_LEVEL;
    static const std::string DEFAULT_SINKS;
    static const std::string DEFAULT_FILE;
    static const std::string DEFAULT_FORMAT;
    static const std::string DEFAULT_PATTERN;

private:
    const LogLevel level;
    const std::shared_ptr<Formatter> formatter;
    const std::shared_ptr<Sink> sink;
};
