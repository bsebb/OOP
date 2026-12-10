#include <memory>
#include <vector>
#include "ConsoleSink.h"
#include "FileSink.h"
#include "Formatter.h"
#include "Logger.h"
#include "MultiSink.h"

int main() {
    std::vector<std::unique_ptr<Sink>> children;
    children.push_back(std::make_unique<ConsoleSink>());
    children.push_back(std::make_unique<FileSink>("app.log"));
    std::shared_ptr<Sink> both = std::make_shared<MultiSink>(std::move(children));

    Logger logger("Main", LogLevel::TRACE, std::make_shared<Formatter>("[%t] [%l] %n: %m"), both);
    logger.info("Hello"); // on the screen AND in app.log
    return 0;
}
