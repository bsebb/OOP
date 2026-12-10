#include "SelfTest.h"

#include <memory>
#include <string>
#include "ArrayQueue.h"
#include "CircularQueue.h"
#include "ConsoleSink.h"
#include "Exceptions.h"
#include "LinkedQueue.h"
#include "Logger.h"
#include "PatternFormatter.h"

namespace {

int failures = 0;

void check(const Logger& log, bool ok, const std::string& what) {
    if (ok) {
        log.info("ok   " + what);
    } else {
        log.error("FAIL " + what);
        failures++;
    }
}

// The same test for any Queue<T>: it only talks to the interface.
template <typename T>
void fifoTest(const Logger& log, Queue<T>& queue, const std::vector<T>& items) {
    for (const T& item : items) {
        queue.enqueue(item);
    }
    check(log, queue.size() == items.size(), queue.describe() + ": size " + std::to_string(items.size()));
    bool inOrder = true;
    for (const T& expected : items) {
        inOrder = inOrder && queue.dequeue() == expected;
    }
    check(log, inOrder, queue.describe() + ": first in, first out");
    check(log, queue.isEmpty(), queue.describe() + ": empty after draining");
    try {
        queue.dequeue();
        check(log, false, queue.describe() + ": dequeue on empty throws");
    } catch (const QueueEmptyException& e) {
        check(log, true, queue.describe() + ": dequeue on empty throws (" + e.what() + ")");
    }
}

void queueTests(const Logger& log) {
    CircularQueue<int> circular(3);
    fifoTest<int>(log, circular, {1, 2, 3});

    // wrap around: head and tail pass the end of the array
    circular.enqueue(10);
    circular.enqueue(20);
    circular.dequeue();
    circular.enqueue(30);
    circular.enqueue(40);
    check(log, circular.isFull(), "circular(3): full after wrapping");
    try {
        circular.enqueue(50);
        check(log, false, "circular(3): enqueue on full throws");
    } catch (const QueueFullException& e) {
        check(log, true, std::string("circular(3): enqueue on full throws (") + e.what() + ")");
    }
    check(log, circular.dequeue() == 20 && circular.dequeue() == 30 && circular.dequeue() == 40,
          "circular(3): order kept across the wrap");

    LinkedQueue<std::string> linked;
    fifoTest<std::string>(log, linked, {"north", "south", "express", "east"});
    check(log, !linked.isFull(), "linked: never full");

    ArrayQueue<std::string> array(2);
    fifoTest<std::string>(log, array, {"a", "b", "c", "d", "e"});
    check(log, array.capacity() == 8, "array(2): grew 2 -> 4 -> 8");

    ArrayQueue<int> wrapped(4);
    wrapped.enqueue(1);
    wrapped.enqueue(2);
    wrapped.dequeue();
    for (int i = 3; i <= 9; i++) {
        wrapped.enqueue(i); // grows while head is not at 0
    }
    bool ordered = true;
    for (int i = 2; i <= 9; i++) {
        ordered = ordered && wrapped.dequeue() == i;
    }
    check(log, ordered, "array(4): order kept when growing from a shifted head");
}

} // namespace

int runSelfTest() {
    // the self-test builds its own console logger by hand, no config needed
    const Logger log("SelfTest", LogLevel::TRACE,
                     std::make_shared<PatternFormatter>("[%l] %n: %m"), std::make_shared<ConsoleSink>());
    log.info("queues with int and std::string");
    queueTests(log);
    log.info(failures == 0 ? "self-test passed" : std::to_string(failures) + " check(s) failed");
    return failures == 0 ? 0 : 1;
}
