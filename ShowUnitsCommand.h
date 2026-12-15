#pragma once
#include <string>

#include "Command.h"

class GameFacade;

class ShowUnitsCommand : public Command {
private:
    GameFacade& receiver;
    std::string message;

public:
    ShowUnitsCommand(GameFacade& receiver);
    bool execute() override;
    std::string getMessage() const override;
};
