#include "ResearchCommand.h"
#include "GameFacade.h"

ResearchCommand::ResearchCommand(GameFacade& receiver, BuildingType type) : receiver(receiver), type(type) {}

bool ResearchCommand::execute() {
    return receiver.research(type, message);
}

std::string ResearchCommand::getMessage() const {
    return message;
}
