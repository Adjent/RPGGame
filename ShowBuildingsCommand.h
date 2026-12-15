#pragma once
#include <string>

#include "Command.h"

class GameFacade;

class ShowBuildingsCommand : public Command {
private:
    GameFacade& receiver;
    std::string message;

public:
    ShowBuildingsCommand(GameFacade& receiver);
    bool execute() override;
    std::string getMessage() const override;
};
