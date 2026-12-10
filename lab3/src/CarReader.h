#pragma once

#include <string>
#include "Car.h"

// Reads cars one record at a time. After the reader is chosen from the
// input key, the rest of the program only knows this interface.
class CarReader {
public:
    virtual ~CarReader() = default;

    // True while there is another record, valid or not.
    virtual bool hasNext() = 0;

    // Consumes the next record. A broken record throws InvalidCarException;
    // it is consumed anyway, so the following call reads the next car.
    virtual Car next() = 0;

    virtual std::string describe() const = 0;
};
