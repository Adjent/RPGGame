#include <stdexcept>

#include "LoggerFactory.h"
#include "ConsoleLogger.h"
#include "FileLogger.h"
#include "NullLogger.h"

std::unique_ptr<ILogger> LoggerFactory::createLogger(const std::string& type, const std::string& argument, std::shared_ptr<ILogFormatter> formatter) {
    if (type == "console") return std::make_unique<ConsoleLogger>();
    if (type == "null") return std::make_unique<NullLogger>();
    if (type == "file") {
        if (argument.empty()) throw std::invalid_argument("A file name is required: set_logger file <name>");
        return std::make_unique<FileLogger>(argument, std::move(formatter));
    }
    throw std::invalid_argument("Unknown logger '" + type + "'. Use console, file <name> or null");
}
