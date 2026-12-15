#pragma once
#include <string>

#include "Command.h"

class GameFacade;
class Base;
class UnitFactory;

class ProduceUnitCommand : public Command {
private:
    GameFacade& receiver;
    Base* base;
    UnitFactory* factory;
    std::string message;

public:
    ProduceUnitCommand(GameFacade& receiver, Base* base, UnitFactory* factory);
    bool execute() override;
    std::string getMessage() const override;
};
