#include "StatusCommand.h"
#include "GameFacade.h"

StatusCommand::StatusCommand(GameFacade& receiver) : receiver(receiver) {}

bool StatusCommand::execute() {
    message = receiver.getStatus();
    return false;
}

std::string StatusCommand::getMessage() const {
    return message;
}
