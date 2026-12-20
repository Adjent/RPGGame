#include "NullLogger.h"

void NullLogger::log(const LogEvent&) {}

void NullLogger::setFormatter(std::shared_ptr<ILogFormatter>) {}

std::string NullLogger::getName() const {
    return "null";
}
