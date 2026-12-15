#pragma once
#include <string>

#include "Command.h"

class GameFacade;
class Unit;

class CollectResourcesCommand : public Command {
private:
    GameFacade& receiver;
    Unit* unit;
    std::string message;

public:
    CollectResourcesCommand(GameFacade& receiver, Unit* unit);
    bool execute() override;
    std::string getMessage() const override;
};
