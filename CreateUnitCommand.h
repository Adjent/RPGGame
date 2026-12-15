#pragma once
#include <string>

#include "Command.h"

class GameFacade;
class Base;
class UnitFactory;

class CreateUnitCommand : public Command {
private:
    GameFacade& receiver;
    Base* base;
    UnitFactory* factory;
    int x;
    int y;
    std::string message;

public:
    CreateUnitCommand(GameFacade& receiver, Base* base, UnitFactory* factory, int x, int y);
    bool execute() override;
    std::string getMessage() const override;
};
