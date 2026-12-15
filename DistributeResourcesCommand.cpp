#include "DistributeResourcesCommand.h"
#include "GameFacade.h"

DistributeResourcesCommand::DistributeResourcesCommand(GameFacade& receiver, int swamp, int plains) : receiver(receiver), swamp(swamp), plains(plains) {}

bool DistributeResourcesCommand::execute() {
    receiver.distributeResources(swamp, plains, message);
    return false;
}

std::string DistributeResourcesCommand::getMessage() const {
    return message;
}
