#include "Clock.h"

#include <ctime>

std::string currentTime() {
    std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_r(&now, &local); // the _r version is safe when the async sink thread is running
    char buffer[16];
    std::strftime(buffer, sizeof(buffer), "%H:%M:%S", &local);
    return std::string(buffer);
}
