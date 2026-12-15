#pragma once
#include <string>

#include "Command.h"

class GameFacade;

class DistributeResourcesCommand : public Command {
private:
    GameFacade& receiver;
    int swamp;
    int plains;
    std::string message;

public:
    DistributeResourcesCommand(GameFacade& receiver, int swamp, int plains);
    bool execute() override;
    std::string getMessage() const override;
};
