#pragma once

#include "Logger.h"
#include "Refuelable.h"
#include "Stats.h"

class ElectricStation final : public Refuelable {
public:
    ElectricStation(Stats& sharedStats, Logger serviceLogger);

    bool accepts(CarType type) const override;
    void refuel(const Car& car) override;
    std::string describe() const override;

private:
    Stats& stats; // shared with every other service, not owned
    const Logger logger;
};
