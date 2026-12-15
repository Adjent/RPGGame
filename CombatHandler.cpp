#include "CombatHandler.h"
#include "GameFacade.h"
#include "AttackCommand.h"
#include "Unit.h"

CombatHandler::CombatHandler(GameFacade& facade) : facade(facade) {}

bool CombatHandler::canHandle(const std::string& name) const {
    return name == "attack";
}

HandleResult CombatHandler::process(const std::vector<std::string>& words) {
    int number = 0;
    if (words.size() > 2 || (words.size() == 2 && !parseNumber(words[1], number))) {
        return reply("Invalid argument. Usage: attack [number]");
    }

    Unit* player = facade.getPlayerUnit();


    if (player == nullptr || player->isDead()) return reply("You have no hero to attack with.");

    std::vector<AttackTarget> targets = facade.getTargetsInRange(player);

    if (targets.empty()) return reply("No targets in range!");

    if (words.size() == 1) {
        facade.printTargets(targets);
        return reply("Choose a target with: attack <number>");
    }

    if (number < 1 || number > static_cast<int>(targets.size())) {
        return reply("Invalid argument. Type 'attack' to list the targets in range.");
    }

    AttackCommand command(facade, player, targets[number - 1]);
    return run(command);
}

std::string CombatHandler::describe() const {
    return "attack [number] - list targets in range / attack the chosen one\n";
}
