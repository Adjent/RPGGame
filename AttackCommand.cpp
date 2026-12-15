#include "AttackCommand.h"
#include "GameFacade.h"

AttackCommand::AttackCommand(GameFacade& receiver, Unit* attacker, AttackTarget target) : receiver(receiver), attacker(attacker), target(target) {}

bool AttackCommand::execute() {
    bool success = false;

    if (target.unit != nullptr)success = receiver.attack(attacker, target.unit);
    else if (target.building != nullptr)success = receiver.attack(attacker, target.building);

    message = success ? "Attack completed!" : "Attack failed!";
    return success;
}

std::string AttackCommand::getMessage() const {
    return message;
}
