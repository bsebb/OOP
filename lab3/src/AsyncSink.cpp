#include "AsyncSink.h"

#include <stdexcept>
#include <vector>

AsyncSink::AsyncSink(std::unique_ptr<Sink> target, std::unique_ptr<Queue<std::string>> buffer)
    : inner(std::move(target)), pending(std::move(buffer)) {
    if (!inner || !pending) {
        throw std::invalid_argument("AsyncSink needs a sink to wrap and a queue to buffer lines in");
    }
    worker = std::thread(&AsyncSink::drainLoop, this);
}

AsyncSink::~AsyncSink() {
    close();
}

void AsyncSink::write(const std::string& line) {
    {
        std::lock_guard<std::mutex> guard(lock);
        if (!closing) {
            pending->enqueue(line);
            wake.notify_one();
            return;
        }
    }
    // after close() there is no thread any more, so write directly instead of losing the line
    inner->write(line);
}

void AsyncSink::close() {
    {
        std::lock_guard<std::mutex> guard(lock);
        if (closing) {
            return;
        }
        closing = true;
    }
    wake.notify_one();
    worker.join(); // returns only after drainLoop wrote the last queued line
}

void AsyncSink::drainLoop() {
    std::vector<std::string> batch;
    while (true) {
        {
            std::unique_lock<std::mutex> guard(lock);
            wake.wait(guard, [this] { return closing || !pending->isEmpty(); });
            if (pending->isEmpty() && closing) {
                return;
            }
            while (!pending->isEmpty()) {
                batch.push_back(pending->dequeue());
            }
        }
        // the slow part (the real write) happens without holding the lock
        for (const std::string& line : batch) {
            inner->write(line);
        }
        batch.clear();
    }
}
