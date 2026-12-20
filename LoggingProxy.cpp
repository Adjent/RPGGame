#include <exception>

#include "LoggingProxy.h"
#include "LoggerFactory.h"
#include "LogFormatterFactory.h"
#include "NullLogger.h"
#include "TextFormatter.h"

LoggingProxy::LoggingProxy() : currentLogger(std::make_unique<NullLogger>()), formatter(std::make_shared<TextFormatter>()) {}

LoggingProxy::LoggingProxy(std::unique_ptr<ILogger> logger, std::shared_ptr<ILogFormatter> newFormatter)
    : currentLogger(std::move(logger)), formatter(std::move(newFormatter)) {
    if (currentLogger == nullptr) currentLogger = std::make_unique<NullLogger>();
    if (formatter == nullptr) formatter = std::make_shared<TextFormatter>();
    currentLogger->setFormatter(formatter);
}

void LoggingProxy::log(const LogEvent& event) {
    try {
        currentLogger->log(event);
    }
    catch (const std::exception& error) {
        pendingError = std::string(error.what()) + ". Logging is stopped";
        currentLogger = std::make_unique<NullLogger>();
    }
}

bool LoggingProxy::takeError(std::string& message) {
    if (pendingError.empty()) return false;

    message = pendingError;
    pendingError.clear();
    return true;
}

bool LoggingProxy::clear() {
    return currentLogger->clear();
}

bool LoggingProxy::clearLog(std::string& message) {
    try {
        if (!clear()) {
            message = "Nothing to clear: the logger is " + getName();
            return false;
        }
    }
    catch (const std::exception& error) {
        message = error.what();
        return false;
    }
    message = "Log cleared: " + getName();
    return true;
}

void LoggingProxy::setFormatter(std::shared_ptr<ILogFormatter> newFormatter) {
    if (newFormatter == nullptr) return;
    currentLogger->setFormatter(newFormatter);
    formatter = std::move(newFormatter);
}

std::string LoggingProxy::getName() const {
    return currentLogger->getName();
}

bool LoggingProxy::writesToConsole() const {
    return currentLogger->writesToConsole();
}

void LoggingProxy::setLogger(std::unique_ptr<ILogger> logger) {
    if (logger == nullptr) logger = std::make_unique<NullLogger>();
    logger->setFormatter(formatter);
    currentLogger = std::move(logger);
    pendingError.clear();
}

bool LoggingProxy::setLoggerFromString(const std::string& type, const std::string& argument, std::string& message) {
    try {
        setLogger(LoggerFactory::createLogger(type, argument, formatter));
    }
    catch (const std::exception& error) {
        message = error.what();
        return false;
    }
    message = "Logger: " + currentLogger->getName();
    return true;
}

bool LoggingProxy::setFormatterFromString(const std::string& type, std::string& message) {
    std::shared_ptr<ILogFormatter> newFormatter = LogFormatterFactory::createFormatter(type);

    if (newFormatter == nullptr) {
        message = "Unknown format '" + type + "'. Use text, json or csv";
        return false;
    }
    try {
        setFormatter(newFormatter);
    }
    catch (const std::exception& error) {
        message = error.what();
        return false;
    }
    message = "Log format: " + formatter->getName();
    return true;
}

std::string LoggingProxy::getFormatterName() const {
    return formatter->getName();
}
