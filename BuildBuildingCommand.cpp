#include "BuildBuildingCommand.h"
#include "GameFacade.h"

BuildBuildingCommand::BuildBuildingCommand(GameFacade& receiver, BuildingType type) : receiver(receiver), type(type) {}

bool BuildBuildingCommand::execute() {
    return receiver.buildBuilding(type, message);
}

std::string BuildBuildingCommand::getMessage() const {
    return message;
}
