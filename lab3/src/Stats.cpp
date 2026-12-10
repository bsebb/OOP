#include "Stats.h"

void Stats::recordRead() { total++; }
void Stats::recordRejected() { rejected++; }
void Stats::recordUnserved() { unserved++; }

void Stats::recordRefuel(const Car& car) {
    served++;
    if (car.type() == CarType::ELECTRIC) {
        electric++;
        consumptionElectric += car.consumption();
    } else {
        gas++;
        consumptionGas += car.consumption();
    }
    if (car.passengers() == Passengers::PEOPLE) {
        people++;
    } else {
        robots++;
    }
    if (car.isDining()) {
        dining++;
    } else {
        notDining++;
    }
}

void Stats::recordDinner(const Car& car) {
    if (car.passengers() == Passengers::PEOPLE) {
        dinnersPeople++;
    } else {
        dinnersRobots++;
    }
}

long long Stats::getTotal() const { return total; }
long long Stats::getRejected() const { return rejected; }
long long Stats::getServed() const { return served; }
long long Stats::getUnserved() const { return unserved; }

namespace {
std::string field(const std::string& key, long long value) {
    return "\"" + key + "\": " + std::to_string(value);
}
} // namespace

std::string Stats::toJson() const {
    const std::string in = "    ";
    return "{\n" +
           in + field("TOTAL", total) + ",\n" +
           in + field("REJECTED", rejected) + ",\n" +
           in + field("ELECTRIC", electric) + ",\n" +
           in + field("GAS", gas) + ",\n" +
           in + field("PEOPLE", people) + ",\n" +
           in + field("ROBOTS", robots) + ",\n" +
           in + field("DINING", dining) + ",\n" +
           in + field("NOT_DINING", notDining) + ",\n" +
           in + "\"DINING_BY\": {" + field("PEOPLE", dinnersPeople) + ", " + field("ROBOTS", dinnersRobots) + "},\n" +
           in + "\"CONSUMPTION\": {" + field("ELECTRIC", consumptionElectric) + ", " +
                field("GAS", consumptionGas) + "},\n" +
           in + field("SERVED", served) + ",\n" +
           in + field("UNSERVED", unserved) + "\n" +
           "}";
}

std::string Stats::toOneLine() const {
    std::string line = toJson();
    std::string out;
    bool lastWasSpace = false;
    for (const char c : line) {
        const bool space = c == '\n' || c == ' ';
        if (space && lastWasSpace) {
            continue;
        }
        out += c == '\n' ? ' ' : c;
        lastWasSpace = space;
    }
    return out;
}
