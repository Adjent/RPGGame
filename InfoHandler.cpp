#include "InfoHandler.h"
#include "GameFacade.h"
#include "StatusCommand.h"
#include "ShowUnitsCommand.h"
#include "ShowBuildingsCommand.h"

InfoHandler::InfoHandler(GameFacade& facade) : facade(facade) {}

bool InfoHandler::canHandle(const std::string& name) const {
    return name == "status" || name == "units" || name == "buildings";
}

HandleResult InfoHandler::process(const std::vector<std::string>& words) {
    if (words.size() != 1) return reply("Invalid argument. Usage: " + words[0]);
    if (words[0] == "units") {
        ShowUnitsCommand command(facade);
        return run(command);
    }

    if (words[0] == "buildings") {
        ShowBuildingsCommand command(facade);
        return run(command);
    }

    StatusCommand command(facade);
    return run(command);
}

std::string InfoHandler::describe() const {
    return "status - show hero, resources and game state\n"
        "units - show all units on the field\n"
        "buildings - show all buildings on the field\n";
}
