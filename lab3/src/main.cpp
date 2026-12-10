#include <memory>
#include <vector>
#include "ConsoleSink.h"
#include "FileSink.h"
#include "JsonFormatter.h"
#include "Logger.h"
#include "MultiSink.h"
#include "PatternFormatter.h"

int main() {
    std::vector<std::unique_ptr<Sink>> children;
    children.push_back(std::make_unique<ConsoleSink>());
    children.push_back(std::make_unique<FileSink>("app.log"));
    std::shared_ptr<Sink> both = std::make_shared<MultiSink>(std::move(children));

    Logger plain("Main", LogLevel::TRACE, std::make_shared<PatternFormatter>("[%t] [%l] %n: %m"), both);
    plain.info("Hello"); // on the screen AND in app.log
    plain.info("name in message: %n stays as is");

    Logger json("Dispatcher", LogLevel::TRACE, std::make_shared<JsonFormatter>(), both);
    json.error("No station for car 7");
    json.warn("quotes \"inside\", a back\\slash and a\ttab: all escaped");
    return 0;
}
