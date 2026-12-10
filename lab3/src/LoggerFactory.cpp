#include "LoggerFactory.h"

#include <filesystem>
#include <sstream>
#include <vector>
#include "AsyncSink.h"
#include "ConsoleSink.h"
#include "Exceptions.h"
#include "FileSink.h"
#include "JsonFormatter.h"
#include "LinkedQueue.h"
#include "MultiSink.h"
#include "PatternFormatter.h"

const std::string LoggerFactory::DEFAULT_LEVEL   = "INFO";
const std::string LoggerFactory::DEFAULT_SINKS   = "console";
const std::string LoggerFactory::DEFAULT_FILE    = "app.log";
const std::string LoggerFactory::DEFAULT_FORMAT  = "pattern";
const std::string LoggerFactory::DEFAULT_PATTERN = "[%t] [%l] %n: %m";

namespace {

std::string trim(const std::string& s) {
    const auto start = s.find_first_not_of(" \t");
    if (start == std::string::npos) {
        return "";
    }
    return s.substr(start, s.find_last_not_of(" \t") - start + 1);
}

std::vector<std::string> splitSinkNames(const std::string& list) {
    std::vector<std::string> names;
    std::stringstream stream(list);
    std::string item;
    while (std::getline(stream, item, ',')) {
        const std::string name = trim(item);
        if (name.empty()) {
            throw ConfigException("log.sinks = " + list + ": empty sink name in the list");
        }
        names.push_back(name);
    }
    if (names.empty()) {
        throw ConfigException("log.sinks is empty, name at least one of: console, file");
    }
    return names;
}

// Reads a log.* key. A missing key is not an error: the default is used and a
// warning is remembered, to be logged once the logger exists.
std::string readOrDefault(const Config& config, const std::string& key, const std::string& fallback,
                          const std::string& note, std::vector<std::string>& warnings) {
    const std::optional<std::string> value = config[key];
    if (value.has_value()) {
        return *value;
    }
    warnings.push_back(key + " is missing, using the default '" + fallback + "'" + note);
    return fallback;
}

} // namespace

LoggerFactory LoggerFactory::fromConfig(const Config& config) {
    std::vector<std::string> warnings;

    const std::string levelText = readOrDefault(config, "log.level", DEFAULT_LEVEL, "", warnings);
    const std::optional<LogLevel> level = parseLogLevel(levelText);
    if (!level.has_value()) {
        throw ConfigException("log.level = " + levelText + ": unknown level (expected TRACE, INFO, WARN or ERROR)");
    }

    const std::string formatText = readOrDefault(config, "log.format", DEFAULT_FORMAT, "", warnings);
    const bool structured = formatText == "structured" || formatText == "json";
    if (!structured && formatText != "pattern") {
        throw ConfigException("log.format = " + formatText + ": unknown format (expected pattern, structured or json)");
    }
    const std::string pattern = readOrDefault(config, "log.pattern", DEFAULT_PATTERN,
                                              structured ? " (not used, log.format is " + formatText + ")" : "",
                                              warnings);

    const std::string sinkList = readOrDefault(config, "log.sinks", DEFAULT_SINKS, "", warnings);
    const std::vector<std::string> sinkNames = splitSinkNames(sinkList);
    bool wantsFile = false;
    for (const std::string& name : sinkNames) {
        if (name == "file") {
            wantsFile = true;
        } else if (name != "console") {
            throw ConfigException("log.sinks = " + sinkList + ": unknown sink '" + name + "' (expected console or file)");
        }
    }
    // A file sink without log.file still writes somewhere predictable (app.log)
    // instead of stopping the program: losing the screen output for a typo in
    // an optional key would be worse than a log file with a default name.
    const std::string filePath = readOrDefault(config, "log.file", DEFAULT_FILE,
                                               wantsFile ? " (log.sinks has file)" : " (not used, no file sink)",
                                               warnings);

    const std::string asyncText = config.getOr("log.async", "false");
    if (asyncText != "true" && asyncText != "false") {
        throw ConfigException("log.async = " + asyncText + ": expected true or false");
    }

    std::shared_ptr<Formatter> formatter;
    if (structured) {
        formatter = std::make_shared<JsonFormatter>();
    } else {
        formatter = std::make_shared<PatternFormatter>(pattern);
    }

    std::vector<std::unique_ptr<Sink>> sinks;
    for (const std::string& name : sinkNames) {
        if (name == "console") {
            sinks.push_back(std::make_unique<ConsoleSink>());
        } else {
            try {
                sinks.push_back(std::make_unique<FileSink>(filePath));
            } catch (const std::filesystem::filesystem_error& e) {
                throw ConfigException("log.file = " + filePath + ": " + e.code().message());
            }
        }
    }
    std::unique_ptr<Sink> sink;
    if (sinks.size() == 1) {
        sink = std::move(sinks.front());
    } else {
        sink = std::make_unique<MultiSink>(std::move(sinks));
    }
    if (asyncText == "true") {
        // unbounded buffer: a full queue would mean dropping or blocking on log lines
        sink = std::make_unique<AsyncSink>(std::move(sink), std::make_unique<LinkedQueue<std::string>>());
    }

    LoggerFactory factory(*level, std::move(formatter), std::move(sink));

    const Logger self = factory.create("LoggerFactory");
    for (const std::string& note : config.ignoredLines()) {
        self.warn(config.getSource() + ": " + note);
    }
    for (const std::string& warning : warnings) {
        self.warn(warning);
    }
    self.trace("logging ready: level=" + levelToString(*level) + " sinks=" + sinkList +
               " format=" + formatText + (asyncText == "true" ? " async=true" : ""));
    return factory;
}

LoggerFactory::LoggerFactory(LogLevel threshold, std::shared_ptr<Formatter> f, std::shared_ptr<Sink> s)
    : level(threshold), formatter(std::move(f)), sink(std::move(s)) {}

Logger LoggerFactory::create(const std::string& name) const {
    return Logger(name, level, formatter, sink);
}

LogLevel LoggerFactory::getLevel() const {
    return level;
}
