#pragma once

#include "Formatter.h"

// One JSON object per line, so a log database can search the fields:
// {"time":"14:03:22","level":"ERROR","logger":"Dispatcher","message":"No station for car 7"}
class JsonFormatter final : public Formatter {
public:
    std::string format(LogLevel level, const std::string& loggerName,
                       const std::string& message) const override;

    // Escapes ", \ and control characters so the text is a valid JSON string body.
    static std::string escape(const std::string& text);
};
