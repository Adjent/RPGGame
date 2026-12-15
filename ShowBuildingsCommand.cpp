#include "ShowBuildingsCommand.h"
#include "GameFacade.h"

ShowBuildingsCommand::ShowBuildingsCommand(GameFacade& receiver) : receiver(receiver) {}

bool ShowBuildingsCommand::execute() {
    receiver.printBuildingsInfo();
    return false;
}

std::string ShowBuildingsCommand::getMessage() const {
    return message;
}
