#include "Simulation.h"

#include <stdexcept>
#include "Exceptions.h"

Simulation::Simulation(std::unique_ptr<CarReader> carReader, Dispatcher& carDispatcher, Stats& sharedStats,
                       Logger simulationLogger)
    : reader(std::move(carReader)), dispatcher(carDispatcher), stats(sharedStats),
      logger(std::move(simulationLogger)) {
    if (!reader) {
        throw std::invalid_argument("Simulation needs a car reader");
    }
}

void Simulation::run() {
    logger.trace("reading with the " + reader->describe());
    while (reader->hasNext()) {
        stats.recordRead();
        try {
            const Car car = reader->next();
            dispatcher.dispatch(car);
        } catch (const InvalidCarException& e) {
            logger.error(std::string("Car rejected: ") + e.what());
            stats.recordRejected();
        } catch (const NoStationException& e) {
            logger.error(e.what());
            stats.recordUnserved();
        }
    }
    dispatcher.finish();
    logger.info("final stats: " + stats.toOneLine());
}
