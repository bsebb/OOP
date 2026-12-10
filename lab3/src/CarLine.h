#pragma once

#include <istream>
#include <string>
#include <vector>

// One line of cars.txt, already split into words.
struct CarLine {
    std::string text;
    std::vector<std::string> words;
};

// Reads one whole line with std::getline and only then splits it, so a car
// with a missing field cannot pull words from the next line.
std::istream& operator>>(std::istream& in, CarLine& line);
