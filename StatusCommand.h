#pragma once
#include <string>

#include "Command.h"

class GameFacade;

class StatusCommand : public Command {
private:
    GameFacade& receiver;
    std::string message;

public:
    StatusCommand(GameFacade& receiver);
    bool execute() override;
    std::string getMessage() const override;
};
