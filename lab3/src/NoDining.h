#pragma once

#include "Dineable.h"

// The Null Object for a station without a restaurant. It is a real Dineable,
// so CarStation can always call dining->accepts(...) without asking first
// whether there is a restaurant at all.
class NoDining final : public Dineable {
public:
    bool accepts(Passengers passengers) const override;
    void serveDinner(const Car& car) override;
    std::string describe() const override;
};
