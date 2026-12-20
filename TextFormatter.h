#pragma once
#include "ILogFormatter.h"

class TextFormatter : public ILogFormatter {
public:
    std::string format(const LogEvent& event) const override;
    std::string getName() const override;
    std::string getExtension() const override;
};
