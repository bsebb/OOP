#pragma once

#include "Sink.h"

class ConsoleSink final : public Sink {
public:
    void write(const std::string& line) override;
};
