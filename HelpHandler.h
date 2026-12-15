#pragma once
#include "Handler.h"

class HelpHandler : public Handler {
protected:
    bool canHandle(const std::string& name) const override;
    HandleResult process(const std::vector<std::string>& words) override;
    std::string describe() const override;
};
