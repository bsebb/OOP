#pragma once

#include <memory>
#include <vector>
#include "Sink.h"

// A sink made of sinks. Every line goes to every child, in the order given.
// A child can be another MultiSink.
class MultiSink final : public Sink {
public:
    explicit MultiSink(std::vector<std::unique_ptr<Sink>> children);

    void write(const std::string& line) override;

    std::size_t size() const;

private:
    const std::vector<std::unique_ptr<Sink>> sinks;
};
