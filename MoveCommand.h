#pragma once
#include <string>

#include "Command.h"

class GameFacade;
class Unit;

class MoveCommand : public Command {
private:
    GameFacade& receiver;
    Unit* unit;
    int newX;
    int newY;
    std::string message;

public:
    MoveCommand(GameFacade& receiver, Unit* unit, int newX, int newY);
    bool execute() override;
    std::string getMessage() const override;
};
