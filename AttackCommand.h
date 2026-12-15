#pragma once
#include <string>

#include "Command.h"
#include "GameMediator.h"

class GameFacade;
class Unit;

class AttackCommand : public Command {
private:
    GameFacade& receiver;
    Unit* attacker;
    AttackTarget target;
    std::string message;

public:
    AttackCommand(GameFacade& receiver, Unit* attacker, AttackTarget target);
    bool execute() override;
    std::string getMessage() const override;
};
