#pragma once
#include <iostream>

#include "FormattedLogger.h"

class ConsoleLogger : public FormattedLogger {
private:
    std::ostream& out;

protected:
    void write(const std::string& line) override;

public:
    explicit ConsoleLogger(std::ostream& out = std::cout);

    std::string getName() const override;
    bool writesToConsole() const override;
};
