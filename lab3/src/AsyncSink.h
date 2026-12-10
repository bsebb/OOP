#pragma once

#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include "Queue.h"
#include "Sink.h"

// Bonus: write() only puts the line in a queue and returns; a background
// thread takes lines out and hands them to the wrapped sink. Logger does not
// change and does not know the thread exists.
// The destructor (or close()) waits until every queued line is written.
class AsyncSink final : public Sink {
public:
    // buffer is any of my Queue<std::string> implementations; it should never be full
    AsyncSink(std::unique_ptr<Sink> target, std::unique_ptr<Queue<std::string>> buffer);
    ~AsyncSink() override;

    AsyncSink(const AsyncSink&) = delete;
    AsyncSink& operator=(const AsyncSink&) = delete;

    void write(const std::string& line) override;

    // Stop taking new work, write what is queued, join the thread. Safe to call twice.
    void close();

private:
    void drainLoop();

    const std::unique_ptr<Sink> inner;
    std::mutex lock;
    std::condition_variable wake;
    const std::unique_ptr<Queue<std::string>> pending; // one of my queues from Task T1.2, injected
    bool closing = false;
    std::thread worker; // declared last: starts after everything above exists
};
