#include "CarLine.h"

#include <sstream>

std::istream& operator>>(std::istream& in, CarLine& line) {
    std::string raw;
    if (!std::getline(in, raw)) {
        return in;
    }
    if (!raw.empty() && raw.back() == '\r') {
        raw.pop_back();
    }
    line.text = raw;
    line.words.clear();
    std::istringstream split(raw);
    std::string word;
    while (split >> word) {
        line.words.push_back(word);
    }
    return in;
}
