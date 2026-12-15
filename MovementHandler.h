#pragma once
#include "Handler.h"

class GameFacade;

class MovementHandler : public Handler {
private:
    GameFacade& facade;

protected:
    bool canHandle(const std::string& name) const override;
    HandleResult process(const std::vector<std::string>& words) override;
    std::string describe() const override;

public:
    MovementHandler(GameFacade& facade);
};
