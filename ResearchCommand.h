#pragma once
#include <string>

#include "Command.h"
#include "Building.h"

class GameFacade;

class ResearchCommand : public Command {
private:
    GameFacade& receiver;
    BuildingType type;
    std::string message;

public:
    ResearchCommand(GameFacade& receiver, BuildingType type);
    bool execute() override;
    std::string getMessage() const override;
};
