#include "Logger.h"

#include <stdexcept>

Logger::Logger(const std::string& loggerName, LogLevel threshold,
               std::shared_ptr<Formatter> f, std::shared_ptr<Sink> s)
    : name(loggerName), level(threshold), formatter(std::move(f)), sink(std::move(s)) {
    if (!formatter || !sink) {
        throw std::invalid_argument("Logger '" + loggerName + "' needs a formatter and a sink");
    }
}

bool Logger::isEnabled(LogLevel msgLevel) const {
    return static_cast<int>(msgLevel) >= static_cast<int>(level);
}

void Logger::log(LogLevel msgLevel, const std::string& message) const {
    if (!isEnabled(msgLevel)) {
        return;
    }
    sink->write(formatter->format(msgLevel, name, message));
}

void Logger::trace(const std::string& message) const { log(LogLevel::TRACE, message); }
void Logger::info(const std::string& message) const  { log(LogLevel::INFO,  message); }
void Logger::warn(const std::string& message) const  { log(LogLevel::WARN,  message); }
void Logger::error(const std::string& message) const { log(LogLevel::ERROR, message); }

const std::string& Logger::getName() const {
    return name;
}
