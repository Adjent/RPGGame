#include "CollectResourcesCommand.h"
#include "GameFacade.h"
#include "PlayerBase.h"

CollectResourcesCommand::CollectResourcesCommand(GameFacade& receiver, Unit* unit) : receiver(receiver), unit(unit) {}

bool CollectResourcesCommand::execute() {
    bool success = receiver.collectResources(unit, message);
    PlayerBase* base = receiver.getPlayerBase();

    if (base != nullptr)message += "\nResources at base: swamp = " + std::to_string(base->getSwampResources()) + ", plains = " + std::to_string(base->getPlainsResources());
    return success;
}

std::string CollectResourcesCommand::getMessage() const {
    return message;
}
