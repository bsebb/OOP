#pragma once

#include <optional>
#include <stdexcept>
#include <vector>
#include "Exceptions.h"
#include "Queue.h"

// A fixed array used in a circle: when tail reaches the end it continues at 0.
// Slots are std::optional<T> so T does not need a default constructor (Car has none).
template <typename T>
class CircularQueue final : public Queue<T> {
public:
    explicit CircularQueue(std::size_t capacity) : slots(capacity) {
        if (capacity == 0) {
            throw std::invalid_argument("CircularQueue: capacity must be at least 1");
        }
    }

    void enqueue(T item) override {
        if (isFull()) {
            throw QueueFullException("circular", slots.size());
        }
        slots[tail].emplace(std::move(item));
        tail = (tail + 1) % slots.size();
        count++;
    }

    T dequeue() override {
        if (isEmpty()) {
            throw QueueEmptyException("circular");
        }
        T item = std::move(*slots[head]);
        slots[head].reset();
        head = (head + 1) % slots.size();
        count--;
        return item;
    }

    std::size_t size() const override { return count; }
    bool isEmpty() const override { return count == 0; }
    bool isFull() const override { return count == slots.size(); }
    std::string describe() const override { return "circular(" + std::to_string(slots.size()) + ")"; }

private:
    std::vector<std::optional<T>> slots; // sized once in the constructor, never resized
    std::size_t head = 0;
    std::size_t tail = 0;
    std::size_t count = 0;
};
