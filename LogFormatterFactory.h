#pragma once
#include <memory>
#include <string>

#include "ILogFormatter.h"

class LogFormatterFactory {
public:
    static std::shared_ptr<ILogFormatter> createFormatter(const std::string& type);
};
