#include "MultiSink.h"

#include <stdexcept>

MultiSink::MultiSink(std::vector<std::unique_ptr<Sink>> children) : sinks(std::move(children)) {
    for (const std::unique_ptr<Sink>& child : sinks) {
        if (!child) {
            throw std::invalid_argument("MultiSink: a child sink is empty");
        }
    }
}

void MultiSink::write(const std::string& line) {
    for (const std::unique_ptr<Sink>& child : sinks) {
        child->write(line);
    }
}

std::size_t MultiSink::size() const {
    return sinks.size();
}
