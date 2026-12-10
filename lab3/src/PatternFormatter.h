#pragma once

#include "Formatter.h"

// My Lab 2 formatter, now one implementation among others.
// Tokens: %t time, %l level, %n logger name, %m message, %% a literal percent.
class PatternFormatter final : public Formatter {
public:
    explicit PatternFormatter(const std::string& linePattern);

    std::string format(LogLevel level, const std::string& loggerName,
                       const std::string& message) const override;

    const std::string& getPattern() const;

private:
    const std::string pattern;
};
