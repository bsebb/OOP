#pragma once

#include "Dineable.h"
#include "Logger.h"
#include "Stats.h"

class PeopleDinner final : public Dineable {
public:
    PeopleDinner(Stats& sharedStats, Logger serviceLogger);

    bool accepts(Passengers passengers) const override;
    void serveDinner(const Car& car) override;
    std::string describe() const override;

private:
    Stats& stats; // shared with every other service, not owned
    const Logger logger;
};
