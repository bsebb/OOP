#pragma once

#include <memory>
#include "Exceptions.h"
#include "Queue.h"

// Built from my own nodes. No capacity: it grows one node per element.
template <typename T>
class LinkedQueue final : public Queue<T> {
public:
    LinkedQueue() = default;
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    ~LinkedQueue() override {
        // unlink one by one, a long chain of unique_ptr destructors could overflow the stack
        while (head) {
            head = std::move(head->next);
        }
    }

    void enqueue(T item) override {
        auto node = std::make_unique<Node>(std::move(item));
        Node* const added = node.get();
        if (isEmpty()) {
            head = std::move(node);
        } else {
            tail->next = std::move(node);
        }
        tail = added;
        count++;
    }

    T dequeue() override {
        if (isEmpty()) {
            throw QueueEmptyException("linked");
        }
        T item = std::move(head->value);
        head = std::move(head->next);
        count--;
        return item;
    }

    std::size_t size() const override { return count; }
    bool isEmpty() const override { return count == 0; }
    std::string describe() const override { return "linked"; }

private:
    struct Node {
        explicit Node(T item) : value(std::move(item)) {}
        T value;
        std::unique_ptr<Node> next;
    };

    std::unique_ptr<Node> head; // owns the whole chain
    Node* tail = nullptr;       // borrowed, valid while count > 0
    std::size_t count = 0;
};
