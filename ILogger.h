#pragma once
#include <memory>
#include <string>

#include "LogEvent.h"
#include "ILogFormatter.h"

class ILogger {
public:
    virtual ~ILogger() = default;
    virtual void log(const LogEvent& event) = 0;
    virtual void setFormatter(std::shared_ptr<ILogFormatter> formatter) = 0;
    virtual std::string getName() const = 0;

    virtual bool writesToConsole() const { return false; }
    virtual bool clear() { return false; }
    void record(LogLevel level, const std::string& source, const std::string& message) {
        log(LogEvent(level, source, message));
    }
};
