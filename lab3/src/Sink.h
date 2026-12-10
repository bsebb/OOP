#pragma once

#include <string>

// Where a finished log line goes. Logger only ever holds this type,
// so it never knows if the line ends up on screen, in a file, or both.
class Sink {
public:
    virtual ~Sink() = default;

    virtual void write(const std::string& line) = 0;
};
