#pragma once
#include <string>

#include "Command.h"

class GameFacade;
class Base;

class HealCommand : public Command {
private:
    GameFacade& receiver;
    Base* base;
    std::string message;

public:
    HealCommand(GameFacade& receiver, Base* base);
    bool execute() override;
    std::string getMessage() const override;
};
