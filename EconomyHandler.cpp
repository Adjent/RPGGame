#include "EconomyHandler.h"
#include "PlayerBase.h"
#include "GameFacade.h"
#include "CollectResourcesCommand.h"
#include "ResearchCommand.h"
#include "BuildBuildingCommand.h"
#include "HealCommand.h"
#include "Unit.h"

EconomyHandler::EconomyHandler(GameFacade& facade) : facade(facade) {}

bool EconomyHandler::canHandle(const std::string& name) const {
    return name == "collect" || name == "research" || name == "build" || name == "heal";
}

HandleResult EconomyHandler::process(const std::vector<std::string>& words) {
    if ((words[0] == "collect" || words[0] == "heal") && words.size() != 1) {
        return reply("Invalid argument. Usage: " + words[0]);
    }

    BuildingType type = BuildingType::Hospital;

    if ((words[0] == "research" || words[0] == "build") && (words.size() != 2 || !parseBuildingType(words[1], type))) {
        return reply("Invalid argument. Usage: " + words[0] + " <hospital|weaponsmith|armorsmith>");
    }
    Unit* player = facade.getPlayerUnit();

    if (player == nullptr || player->isDead()) return reply("You have no hero.");

    if (words[0] == "collect") {
        CollectResourcesCommand command(facade, player);
        return run(command);
    }

    if (words[0] == "heal") {
        HealCommand command(facade, facade.getPlayerBase());
        return run(command);
    }

    if (words[0] == "research") {
        ResearchCommand command(facade, type);
        return run(command);
    }

    BuildBuildingCommand command(facade, type);
    return run(command);
}

std::string EconomyHandler::describe() const {
    return "collect - collect the resource on your current cell\n"
        "research <building> - research hospital, weaponsmith or armorsmith\n"
        "build <building> - build a researched building on your cell\n"
        "heal - heal at your base (needs <50% HP)\n";
}
