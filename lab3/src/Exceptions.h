#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>

// Root of every error this program throws on purpose. Nothing catches it
// directly: every catch names the exact subtype it knows how to handle.
class StationError : public std::runtime_error {
public:
    explicit StationError(const std::string& message) : std::runtime_error(message) {}
};

// The configuration cannot be run as written. Not caught in main on purpose,
// a wrong config should stop the program loudly.
class ConfigException final : public StationError {
public:
    explicit ConfigException(const std::string& message) : StationError("config: " + message) {}
};

// One car record could not become a Car. Carries the car id when the id
// itself was readable, and the record number (1-based) either way.
// Caught by the read loop: logged, counted as rejected, and skipped.
class InvalidCarException final : public StationError {
public:
    InvalidCarException(std::optional<long long> carId, std::size_t recordNumber, const std::string& why)
        : StationError(describe(carId, recordNumber, why)), id(carId), record(recordNumber), reason(why) {}

    std::optional<long long> getCarId() const { return id; }
    std::size_t getRecord() const { return record; }
    const std::string& getReason() const { return reason; }

private:
    static std::string describe(std::optional<long long> carId, std::size_t recordNumber, const std::string& why) {
        if (carId.has_value()) {
            return "car " + std::to_string(*carId) + ": " + why;
        }
        return "record " + std::to_string(recordNumber) + ": " + why;
    }

    std::optional<long long> id;
    std::size_t record;
    std::string reason;
};

// Base for the two ways a queue can refuse an operation.
class QueueException : public StationError {
public:
    explicit QueueException(const std::string& message) : StationError(message) {}
};

// enqueue() on a queue that has no room left. Only CircularQueue throws it.
class QueueFullException final : public QueueException {
public:
    QueueFullException(const std::string& queueKind, std::size_t capacity)
        : QueueException(queueKind + " queue is full (capacity " + std::to_string(capacity) + ")") {}
};

// dequeue() on an empty queue. Asking for a car that is not there is a bug
// in the caller, so it fails loudly instead of handing back nothing.
class QueueEmptyException final : public QueueException {
public:
    explicit QueueEmptyException(const std::string& queueKind)
        : QueueException("dequeue() on an empty " + queueKind + " queue") {}
};

// A valid car that no station could take: either no station has the right
// fuel and restaurant, or every one that has them was full. Thrown by
// Dispatcher::dispatch, caught by the read loop, counted as unserved.
class NoStationException final : public StationError {
public:
    NoStationException(long long carId, const std::string& why)
        : StationError("no station for car " + std::to_string(carId) + ": " + why), id(carId) {}

    long long getCarId() const { return id; }

private:
    long long id;
};
