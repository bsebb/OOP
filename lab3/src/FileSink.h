#pragma once

#include <fstream>
#include <string>
#include "Sink.h"

// Appends every line to a file. Each line is flushed right away, so a crash
// loses nothing that was already written.
class FileSink final : public Sink {
public:
    explicit FileSink(const std::string& filePath);

    void write(const std::string& line) override;

    const std::string& path() const;

private:
    const std::string filePath;
    std::ofstream out;
};
