#pragma once
#include "ILogFormatter.h"

class CsvFormatter : public ILogFormatter {
private:
    static std::string clean(const std::string& field);

public:
    std::string format(const LogEvent& event) const override;
    std::string getName() const override;
    std::string getExtension() const override;
};
