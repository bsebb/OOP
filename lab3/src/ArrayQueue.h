#pragma once

#include <optional>
#include <vector>
#include "Exceptions.h"
#include "Queue.h"

// My third queue: a circular array that doubles when it is full, so it is
// never full. Config word: array. The number in the config is the starting size.
template <typename T>
class ArrayQueue final : public Queue<T> {
public:
    explicit ArrayQueue(std::size_t initialCapacity = 8)
        : slots(initialCapacity == 0 ? 1 : initialCapacity), startCapacity(slots.size()) {}

    void enqueue(T item) override {
        if (count == slots.size()) {
            grow();
        }
        slots[(head + count) % slots.size()].emplace(std::move(item));
        count++;
    }

    T dequeue() override {
        if (isEmpty()) {
            throw QueueEmptyException("array");
        }
        T item = std::move(*slots[head]);
        slots[head].reset();
        head = (head + 1) % slots.size();
        count--;
        return item;
    }

    std::size_t size() const override { return count; }
    bool isEmpty() const override { return count == 0; }
    std::size_t capacity() const { return slots.size(); }
    std::string describe() const override { return "array(" + std::to_string(startCapacity) + ", grows)"; }

private:
    void grow() {
        // copy the elements in queue order into a twice as big array, head back at 0
        std::vector<std::optional<T>> bigger(slots.size() * 2);
        for (std::size_t i = 0; i < count; i++) {
            bigger[i].emplace(std::move(*slots[(head + i) % slots.size()]));
        }
        slots = std::move(bigger);
        head = 0;
    }

    std::vector<std::optional<T>> slots;
    const std::size_t startCapacity;
    std::size_t head = 0;
    std::size_t count = 0;
};
