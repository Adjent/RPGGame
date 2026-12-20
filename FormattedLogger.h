#pragma once
#include "ILogger.h"

class FormattedLogger : public ILogger {
private:
    std::shared_ptr<ILogFormatter> formatter;

protected:
    virtual void write(const std::string& line) = 0;

public:
    FormattedLogger();

    void log(const LogEvent& event) override;
    void setFormatter(std::shared_ptr<ILogFormatter> newFormatter) override;
};
