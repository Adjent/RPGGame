#pragma once
#include <memory>
#include <string>

#include "ILogger.h"

class LoggerFactory {
public:
    static std::unique_ptr<ILogger> createLogger(const std::string& type, const std::string& argument = "", std::shared_ptr<ILogFormatter> formatter = nullptr);
};
