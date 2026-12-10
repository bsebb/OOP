#include "NoDining.h"

bool NoDining::accepts(Passengers) const {
    return false; // nobody eats here
}

void NoDining::serveDinner(const Car&) {
    // nothing to serve; canServe never lets a dining car in, so this is never reached with one
}

std::string NoDining::describe() const {
    return "NONE";
}
