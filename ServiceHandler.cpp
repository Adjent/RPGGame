#include "ServiceHandler.h"
#include "PlayerBase.h"
#include "GameFacade.h"
#include "CreateUnitCommand.h"
#include "ProduceUnitCommand.h"
#include "DistributeResourcesCommand.h"
#include "UnitFactory.h"

ServiceHandler::ServiceHandler(GameFacade& facade, const std::vector<UnitFactory*>& factories) : facade(facade), factories(factories) {
}

bool ServiceHandler::canHandle(const std::string& name) const {
    return name == "create" || name == "produce" || name == "supply";
}

HandleResult ServiceHandler::process(const std::vector<std::string>& words) {
    int first = 0;
    int second = 0;
    int third = 0;

    if (words[0] == "supply") {
        if (words.size() != 3 || !parseNumber(words[1], first) || !parseNumber(words[2], second)) return reply("Invalid argument. Usage: supply <swamp> <plains>");
        DistributeResourcesCommand command(facade, first, second);
        return run(command);
    }

    bool validClass = words.size() >= 2 && parseNumber(words[1], first) && first >= 1 && first <= static_cast<int>(factories.size());

    if (words[0] == "produce") {
        if (words.size() != 2 || !validClass) return reply("Invalid argument. Usage: produce <class number>");
        ProduceUnitCommand command(facade, facade.getPlayerBase(), factories[first - 1]);
        return run(command);
    }

    if (words.size() != 4 || !validClass || !parseNumber(words[2], second) || !parseNumber(words[3], third)) {
        return reply("Invalid argument. Usage: create <class number> <x> <y>");
    }

    CreateUnitCommand command(facade, facade.getPlayerBase(), factories[first - 1], second, third);
    return run(command);
}

std::string ServiceHandler::describe() const {
    return "create <class> <x> <y> -(service)create a unit for your base\n"
        "produce <class> - (service) produce a unit next to your base\n"
        "supply <swamp> <plains> - (service) add resources to your base\n";
}
