#pragma once

#include <string>
#include "Car.h"

// One object for the whole run, injected by reference into every service.
// Two electric stations add to the same ELECTRIC counter, not to two.
class Stats final {
public:
    Stats() = default;
    Stats(const Stats&) = delete;
    Stats& operator=(const Stats&) = delete;

    void recordRead();                 // TOTAL: every record, valid or not
    void recordRejected();             // REJECTED: records that did not become a Car
    void recordRefuel(const Car& car); // type, consumption, passengers, dining, SERVED
    void recordDinner(const Car& car); // DINING_BY
    void recordUnserved();             // valid cars no station could take

    long long getTotal() const;
    long long getRejected() const;
    long long getServed() const;
    long long getUnserved() const;

    // Same keys and order as the generator's stats.json (without SEED, which
    // the car file does not contain), plus SERVED and UNSERVED.
    std::string toJson() const;
    std::string toOneLine() const;

private:
    long long total = 0;
    long long rejected = 0;
    long long electric = 0;
    long long gas = 0;
    long long people = 0;
    long long robots = 0;
    long long dining = 0;
    long long notDining = 0;
    long long dinnersPeople = 0;
    long long dinnersRobots = 0;
    long long consumptionElectric = 0;
    long long consumptionGas = 0;
    long long served = 0;
    long long unserved = 0;
};
