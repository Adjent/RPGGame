#include "ShowUnitsCommand.h"
#include "GameFacade.h"

ShowUnitsCommand::ShowUnitsCommand(GameFacade& receiver) : receiver(receiver) {}

bool ShowUnitsCommand::execute() {
    receiver.printUnitsInfo();
    return false;
}

std::string ShowUnitsCommand::getMessage() const {
    return message;
}
