# Laboratory Report - The Car Station

**Student:** Bahna Sebastian
**Programming language:** C++20
**Repository:** https://github.com/bsebb/OOP (branch `lab-poly-track-1`)

I kept `lab1/` and `lab2/` as they were and started `lab3/` from a copy of my Lab 2 `Logger`, `Formatter`, `ConsoleSink` and `LogLevel`. Every class has its own `.h`/`.cpp` pair in `lab3/src`, except the queues, which are templates and live entirely in their headers. From `lab3/` the whole program builds with one command:

```
g++ -std=c++20 -Wall -Wextra -pthread -o station src/*.cpp
```

It builds without warnings under Apple clang, which is what `g++` runs on macOS. `./station` with no argument runs a self-test: the three queues with `int` and `std::string`, then hard-coded cars through stations I build by hand in `SelfTest.cpp`. `./station stations-good.conf` runs the real simulation, and `./verify.sh path/to/generator` runs the generator for several seeds and both formats and compares my output with `stats.json`.

## 1. Interfaces

Every collaborator is an abstract class with only pure virtual methods and a virtual destructor, declared before any implementation. All implementations are `final`.

| Interface | Implementations |
|---|---|
| `Sink` | `ConsoleSink`, `FileSink`, `MultiSink`, `AsyncSink` (bonus) |
| `Formatter` | `PatternFormatter`, `JsonFormatter` |
| `CarReader` | `LinesCarReader`, `JsonCarReader` |
| `Queue<T>` | `CircularQueue<T>`, `LinkedQueue<T>`, `ArrayQueue<T>` |
| `Refuelable` | `ElectricStation`, `GasStation` |
| `Dineable` | `PeopleDinner`, `RobotDinner`, `NoDining` |

`Queue<T>` is the only interface with a method that has a body: `isFull()` returns `false` unless a queue overrides it, like the `default` method in the handout. Only `CircularQueue` overrides it. My third queue is `ArrayQueue` (config word `array`), a circular array that doubles its size when it runs out of room. Each interface also has a `describe()` method, so a station can log what it was built from without knowing the classes: `station north built: fuel=ELECTRIC restaurant=PEOPLE queue=circular(8)`.

The call I followed is `sink->write(line)` in `Logger::log`. `Logger` holds a `const std::shared_ptr<Sink>`, and `Logger.h` does not include any concrete sink. At compile time the compiler only knows that `write` is a virtual function of `Sink`. Which body runs is decided at run time through the object's vtable, and the object was picked earlier in `LoggerFactory::fromConfig` from the words in `log.sinks`. With `log.sinks = console, file` the factory builds a `MultiSink` holding a `ConsoleSink` and a `FileSink`, so one `write` call becomes `MultiSink::write`, which calls `ConsoleSink::write` and then `FileSink::write`. With `log.async = true` the same call lands in `AsyncSink::write`, which only queues the line. The real write happens later on another thread. `Logger` is identical in all of these cases, and that is the point of the interface.

`queue->dequeue()` in `CarStation::serveCars` works the same way. The station holds a `std::unique_ptr<Queue<Car>>`, and `StationFactory::create` decided from the word `circular`, `linked` or `array` which `dequeue` will run.

The concrete classes are chosen in three places:

- `LoggerFactory.cpp` picks the sinks, the formatter and the optional `AsyncSink`.
- `StationFactory.cpp` picks the queues, fuel services and restaurants, `NoDining` included.
- `CarReaderFactory.cpp` picks the reader from the extension of `input` (`.txt` or `.json`). After that one line the program only holds a `std::unique_ptr<CarReader>`.

The only other file that names concrete classes is `SelfTest.cpp`. It builds stations by hand on purpose, because it covers the "hard-coded cars in main" milestone and does not read a config. `Logger`, `CarStation`, `Dispatcher` and `Simulation` include only interface headers. `AsyncSink` does not name a queue either: `LoggerFactory` passes it a `LinkedQueue<std::string>` through its constructor.

Ownership follows the same rules. Every part is passed in through the constructor, there are no setters, and members are `const` wherever possible. A station owns its parts through `std::unique_ptr`. Formatters and sinks are `std::shared_ptr`, because every logger made by the same `LoggerFactory` shares one formatter and one sink. That way the file is opened once and every logger writes to it. `Stats` is the exception: it is a single object that `main` owns, and every service gets a `Stats&` reference to it. That is how two electric stations add to one `ELECTRIC` counter instead of two. I did not make the counters `static`, because then the self-test and the real run would share them.

## 2. Null Object

My first sketch of `CarStation` stored the restaurant as a raw pointer that could be empty:

```cpp
// before: a station without a restaurant has dining == nullptr
bool CarStation::canServe(const Car& car) const {
    if (!fuel->accepts(car.type())) return false;
    if (!car.isDining()) return true;
    return dining != nullptr && dining->accepts(car.passengers());
}

void CarStation::serveCars() {
    while (!queue->isEmpty()) {
        Car car = queue->dequeue();
        if (car.isDining() && dining != nullptr) {
            dining->serveDinner(car);
        }
        fuel->refuel(car);
    }
}
```

Every method that touches `dining` has to remember the `nullptr` check, and the describe and log code needed a third check to print "NONE". Forgetting one check would crash the program only on stations without a restaurant, which is the kind of bug that slips through testing.

```cpp
// after: NoDining is a real Dineable that accepts nobody
bool NoDining::accepts(Passengers) const { return false; }
void NoDining::serveDinner(const Car&) {}
std::string NoDining::describe() const { return "NONE"; }

bool CarStation::canServe(const Car& car) const {
    return fuel->accepts(car.type()) && (!car.isDining() || dining->accepts(car.passengers()));
}
```

`StationFactory` maps the config word `NONE` to `std::make_unique<NoDining>()`, and the `CarStation` constructor refuses an empty pointer once with `std::invalid_argument`, so the rest of the class never asks. `canServe` became one line. `serveCars` only asks `car.isDining()`, which is a question about the car and not about whether the station has a restaurant. A dining car never reaches a `NoDining` station, because `canServe` returns `false` for it, so the empty `serveDinner` is never called with one. Logging also got simpler: `dining->describe()` prints `NONE` with no special case.

I could use the same idea in a few other places:

- A `NullSink` whose `write` does nothing would be cleaner than a logger with an "off" level.
- An `UnboundedLimit` object could replace the `0` that means "no capacity" in `station.south = ELECTRIC ROBOTS linked 0`.
- A `NoStation` at the end of the dispatcher's list that always throws `NoStationException` would remove the `placed` flag from `Dispatcher::dispatch`.

## 3. Exceptions

All my exceptions inherit from one root, `StationError : std::runtime_error`, in `Exceptions.h`. No `catch` in the program names `StationError`, `std::exception` or `...`. Each `catch` names the exact type it knows how to handle.

```
std::runtime_error
└── StationError
    ├── ConfigException
    ├── InvalidCarException      (car id if readable, record number, reason)
    ├── NoStationException       (car id)
    └── QueueException
        ├── QueueFullException
        └── QueueEmptyException
```

| Exception | Thrown in | Caught in | What happens |
|---|---|---|---|
| `ConfigException` | `LoggerFactory::fromConfig` (unknown sink, level, format, `log.async` value, log file that will not open), `CarReaderFactory::fromConfig` (`input` missing or not `.txt`/`.json`), `readServeEvery` in `main.cpp` | nowhere | leaves `main`, `std::terminate`, exit code 134 with the message on stderr |
| `ConfigException` | `StationFactory::create` (unknown fuel, restaurant or queue word, `circular` without a capacity, wrong word count) | `StationFactory::createAll` | ERROR `broken station line skipped, ...`, the station is not built |
| `ConfigException` | `StationFactory::createAll`, when every `station.*` line was broken | nowhere | the program stops |
| `InvalidCarException` | `carfields::parse*`, `LinesCarReader::next`, `JsonCarReader::next` | `Simulation::run` | ERROR `Car rejected: car 7: unknown type HYDROGEN`, counted as REJECTED, next record |
| `NoStationException` | `Dispatcher::dispatch` | `Simulation::run` | ERROR `no station for car 2: ...`, counted as UNSERVED, next record |
| `QueueFullException` | `CircularQueue::enqueue` | `SelfTest.cpp` only | never thrown in a real run, the dispatcher checks `isFull()` first |
| `QueueEmptyException` | `dequeue()` of all three queues | `SelfTest.cpp` only | never thrown in a real run, `serveCars` loops on `!isEmpty()` |
| `std::filesystem::filesystem_error` | `Config::load`, both reader constructors, `FileSink` constructor | `main`, `run`, `LoggerFactory` | config: one `[ERROR]` line, exit 1. Cars file: ERROR through the logger, exit 1. Log file: turned into a `ConfigException` |
| `std::invalid_argument`, `std::logic_error` | constructor guards (`Car`, `CarStation`, `Logger`, `CircularQueue`), `refuel`/`serveDinner` on the wrong car | nowhere | these mean a bug in my code, not bad input, so they should crash |

The handout says not to make my own copy of a built-in "file not found" exception, so for a missing file I throw `std::filesystem::filesystem_error` with `ENOENT`. `JsonCarReader` has one private `JsonSyntaxError` that never leaves its `.cpp`. `readObject` catches it, skips to the next `}` so the following car can still be read, and throws an `InvalidCarException` instead.

**Empty `dequeue()`: exception.** `dequeue()` returns `T` by value, and for `Queue<Car>` there is no "nothing" `Car` to return, because `Car` has no default constructor and no empty state. Returning `std::optional<T>` would push a check into every caller, which is the same problem as the null check in section 2. The only caller in the program, `serveCars`, already loops on `!queue->isEmpty()`, so an empty `dequeue` can only happen through a bug, and a bug should be loud. The self-test checks that all three queues throw `QueueEmptyException` with a message such as `dequeue() on an empty linked queue`.

**What stops the program and what only gets logged.** The rule I used: if the problem is in one car, skip that car. If it is in the configuration, stop, because every number after it would be wrong.

- A missing config file prints one short `[ERROR] Main: config file 'x' not found (No such file or directory)` line and returns 1, with no stack trace. There is no logger yet at that point, because the logger is configured from that file.
- `log.sinks = console, slack` and `log.level = LOUD` throw `ConfigException`, which I deliberately do not catch in `main`, so the run ends with `libc++abi: terminating due to uncaught exception of type ConfigException: config: log.level = LOUD: unknown level (expected TRACE, INFO, WARN or ERROR)`.
- A missing `log.*` key uses a default and logs a WARN, for example `log.pattern is missing, using the default '[%t] [%l] %n: %m' (not used, log.format is json)`.

**`file` in `log.sinks` without `log.file`.** I write to `app.log` and log a WARN: `log.file is missing, using the default 'app.log' (log.sinks has file)`. The person asked for a file, so a file with a predictable name is closer to what they wanted than no logs at all, and the WARN tells them which file it is. Stopping the program over an optional key would lose the console output too, and that is the output they would use to find the mistake.

**Broken station lines.** The handout says a broken station line is a `ConfigException` and should close the program, but it also says `stations-broken.conf` must run without crashing. I did both, at different levels:

1. `StationFactory::create` always throws `ConfigException` for a bad line.
2. `createAll` catches it per line, logs ERROR and skips that station, so one typo does not hide four good stations.
3. If no station at all is left, `createAll` throws a fatal `ConfigException`.

`stations-broken.conf` keeps `north` and `tiny`, so it runs to the end. A config with only broken stations stops.

## 4. Results

`verify.sh` runs the generator for seeds 42, 7 and 2026 with `--chaos 0`, `5` and `25`, in both `--format lines` and `--format json`, against `stations-good.conf`, and compares every key of `stats.json` except `SEED`. The car file does not contain the seed, so my output has the same keys in the same order without `SEED`, plus `SERVED` and `UNSERVED`. All 18 runs pass. In the table each cell is "mine / stats.json" for TOTAL/REJECTED, and "first/second" for the pairs. The lines and JSON runs of the same seed gave identical numbers, so each row stands for both.

| seed | --chaos | config | TOTAL / REJECTED | ELECTRIC / GAS | PEOPLE / ROBOTS | DINING / NOT_DINING | DINING_BY P / R | CONSUMPTION E / G | vs stats.json | SERVED / UNSERVED |
|---|---|---|---|---|---|---|---|---|---|---|
| 42 | 0 | good | 30 / 0 | 15 / 15 | 15 / 15 | 16 / 14 | 8 / 8 | 445 / 460 | same | 30 / 0 |
| 42 | 5 | good | 35 / 5 | 15 / 15 | 15 / 15 | 16 / 14 | 8 / 8 | 445 / 460 | same | 30 / 0 |
| 42 | 25 | good | 55 / 25 | 15 / 15 | 15 / 15 | 16 / 14 | 8 / 8 | 445 / 460 | same | 30 / 0 |
| 7 | 0 | good | 30 / 0 | 18 / 12 | 15 / 15 | 18 / 12 | 9 / 9 | 454 / 415 | same | 30 / 0 |
| 7 | 5 | good | 35 / 5 | 18 / 12 | 15 / 15 | 18 / 12 | 9 / 9 | 454 / 415 | same | 30 / 0 |
| 7 | 25 | good | 55 / 25 | 18 / 12 | 15 / 15 | 18 / 12 | 9 / 9 | 454 / 415 | same | 30 / 0 |
| 2026 | 0 | good | 30 / 0 | 15 / 15 | 14 / 16 | 15 / 15 | 8 / 7 | 455 / 338 | same | 30 / 0 |
| 2026 | 5 | good | 35 / 5 | 15 / 15 | 14 / 16 | 15 / 15 | 8 / 7 | 455 / 338 | same | 30 / 0 |
| 2026 | 25 | good | 55 / 25 | 15 / 15 | 14 / 16 | 15 / 15 | 8 / 7 | 455 / 338 | same | 30 / 0 |
| 42 | 5 | broken | 35 / 5 | 9 / 4 | 8 / 5 | 2 / 11 | 2 / 0 | 294 / 149 | differs | 13 / 17 |

Seed 7 with `--chaos 25` produced all five kinds of broken car in both formats:

| Kind | Lines reader | JSON reader |
|---|---|---|
| null passengers | `car 6: passengers is null` | same |
| negative consumption | `car 4: negative consumption -48` | same |
| non-numeric consumption | `consumption 'lots' is not a number` | same |
| unknown type | `unknown type HYDROGEN` | same |
| missing field | `car 19: expected 5 fields (id type passengers isDining consumption), got 4: '19 GAS ROBOTS 46'` | `missing field 'isDining'` |

The lines reader catches a missing field because `operator>>` for `CarLine` reads a whole line with `std::getline` and only then splits it with `std::istringstream`. A short line stays short and does not take the id of the next car as its consumption.

**Why `stations-broken.conf` does not match (seed 42, `--chaos 5`, lines).** Three of the five station lines are broken and are skipped with an ERROR:

- `east` uses the unknown queue `teleport`.
- `west` uses the unknown fuel `DIESEL`.
- `south` is `circular` with no capacity.

Only `north = ELECTRIC PEOPLE circular 2` and `tiny = GAS NONE circular 1` are built. Out of the 35 records, the rejected 5 are the same as with the good config: cars 8 and 24 (`lots`), 14 and 19 (`HYDROGEN`) and 34 (no `isDining`). The 30 valid cars end up like this:

- **Served at `north` (9 cars):** 3, 4, 7, 15, 16, 18, 20, 27, 32. These are electric cars that either do not dine or carry people.
- **Served at `tiny` (4 cars):** 10, 21, 26, 31. These are gas cars that do not dine.
- **Unserved, gas + dining people (6 cars):** 1, 11, 12, 13, 22, 25. The only gas station with a people restaurant was `east`, and that line was broken. `tiny` has `NONE`.
- **Unserved, gas + dining robots (3 cars):** 6, 30, 33. Both robot gas stations, `west` and `south`, were broken.
- **Unserved, electric + dining robots (5 cars):** 2, 9, 17, 28, 29. Even the broken file has no electric station with a robot restaurant, and `north` only feeds people.
- **Unserved because the queue was full (3 cars):** car 5 arrived as the fifth car of a round, while `north` (capacity 2) still held cars 3 and 4. Cars 23 and 35 found `tiny` (capacity 1) already holding car 21 and car 31. Each of these logs a WARN (`station tiny is full (1 waiting), car 23 tries the next one`), finds no next station, and becomes `no station for car 23: 1 station(s) could serve it but were full`.

That gives 9 + 4 = 13 served and 6 + 3 + 5 + 3 = 17 unserved. Every other number follows from those 13 cars: 9 electric and 4 gas, consumption 294 and 149 instead of 445 and 460. DINING_BY ROBOTS is 0 because no robot restaurant survived, and DINING is 2 because cars 7 and 32 are the only dining cars that were served. The run ends with exit code 0. `broken.log` holds 25 ERROR lines (3 broken stations, 5 rejected cars, 17 unserved cars) and 4 WARN lines (the missing `log.pattern` and the 3 full queues).

With `log.level = TRACE` I can follow car 7 from the log alone:

```
LinesCarReader: car 7 (ELECTRIC PEOPLE, dining, consumption 24) read
Station north: car 7 added to north's queue (1 waiting)
north/PeopleDinner: Serving dinner to people in car 7
north/ElectricStation: Refueling electric car 7 (consumption 24)
Station north: served 1 car: 7
```

Each service gets a logger named after its station (`north/ElectricStation`), so even at INFO I can see which station refueled which car.

## 5. Reflection

The hardest part was deciding where each exception is caught, more than writing the classes. My first `StationFactory` caught `ConfigException` inside `create` itself, so the fatal case "no station left" became impossible to express. Moving the `try` up one level into `createAll` fixed that. The same thinking made me put the reader `try` around both `reader->next()` and `dispatcher.dispatch(car)` in `Simulation::run`. That one `try` has two `catch` blocks, one for each thing that can go wrong with a single car, and nothing else is caught there.

The JSON reader was the most code for the least grade. Writing it by hand taught me why the handout warns about `"passengers": null`. My parser keeps `null` as its own kind of value, so the reader can say `passengers is null` instead of crashing on a missing string.

What I would do differently:

- Put `Stats` behind an interface too. The services know the concrete `Stats` class, and an interface would let a test count calls without the real counters.
- Use `std::format` for the log messages. All the `+ std::to_string(...)` chains are the ugliest part of the code.

## Bonus: AsyncSink

`AsyncSink` implements `Sink` and wraps another sink. `write()` only takes a mutex, puts the line in a queue, and wakes the worker thread through a `std::condition_variable`. The worker takes everything that is queued, releases the lock, and only then calls the slow `inner->write(line)`. The buffer is one of my own queues, a `LinkedQueue<std::string>` that `LoggerFactory` passes in. It is unbounded on purpose, because a full buffer would mean either blocking the program or dropping lines. `log.async = true` in the config is the only thing that turns it on (see `config-async.conf`). `Logger` did not change at all.

The end of the program is handled by RAII. `~AsyncSink()` calls `close()`, which sets `closing`, wakes the worker, and `join()`s it. The worker only returns once the queue is empty and `closing` is set, so every line written before `close()` reaches the file. A `write` that arrives after `close()` goes straight to the inner sink instead of being lost.

**What happens to the queued lines in a crash.** They are lost, and they are the last ones before the crash. I tested this with a config where every station line is broken and `log.async = true`. `StationFactory` logs three ERROR lines and then throws the fatal `ConfigException`, so `std::terminate` calls `abort()` and no destructor runs. In five runs, `app-async.log` once held only the first of the three lines and four times all three. The same config with `log.async = false` writes all three every time, because `FileSink` flushes after each line. The lines most likely to be lost are exactly the ones that explain the crash, which is why real libraries flush synchronously for ERROR or install a crash handler that drains the queue first.
