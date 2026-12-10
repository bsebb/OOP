#pragma once

#include <cstddef>
#include <string>

// First in, first out, for any element type. The type is fixed when the
// queue is made: Queue<int>, Queue<std::string>, Queue<Car>.
template <typename T>
class Queue {
public:
    virtual ~Queue() = default;

    virtual void enqueue(T item) = 0;

    // Throws QueueEmptyException when there is nothing to take.
    virtual T dequeue() = 0;

    virtual std::size_t size() const = 0;
    virtual bool isEmpty() const = 0;

    // Most queues never fill up. Bounded ones override this.
    virtual bool isFull() const { return false; }

    // For logs: "circular(8)", "linked", "array(8, grows)".
    virtual std::string describe() const = 0;
};
