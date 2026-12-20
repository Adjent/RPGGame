#pragma once
#include "ILogFormatter.h"

class JsonFormatter : public ILogFormatter {
private:
    static std::string escape(const std::string& text);

public:
    std::string format(const LogEvent& event) const override;
    std::string getName() const override;
    std::string getExtension() const override;
};
