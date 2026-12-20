#pragma once
#include <memory>
#include <string>

#include "ILogger.h"

class LoggingProxy : public ILogger {
private:
    std::unique_ptr<ILogger> currentLogger;
    std::shared_ptr<ILogFormatter> formatter;
    std::string pendingError;

public:
    LoggingProxy();
    LoggingProxy(std::unique_ptr<ILogger> logger, std::shared_ptr<ILogFormatter> formatter = nullptr);
    LoggingProxy(const LoggingProxy&) = delete;
    LoggingProxy& operator=(const LoggingProxy&) = delete;

    void log(const LogEvent& event) override;
    void setFormatter(std::shared_ptr<ILogFormatter> newFormatter) override;
    std::string getName() const override;
    bool writesToConsole() const override;

    void setLogger(std::unique_ptr<ILogger> logger);
    bool setLoggerFromString(const std::string& type, const std::string& argument, std::string& message);
    bool setFormatterFromString(const std::string& type, std::string& message);

    std::string getFormatterName() const;
    bool takeError(std::string& message);
    bool clear() override;
    bool clearLog(std::string& message);
};
