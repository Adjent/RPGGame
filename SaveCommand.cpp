#include "SaveCommand.h"
#include "GameFacade.h"

SaveCommand::SaveCommand(GameFacade& receiver, const std::string& filename) : receiver(receiver), filename(filename) {}

bool SaveCommand::execute() {
    receiver.saveGame(filename, message);
    return false;
}

std::string SaveCommand::getMessage() const {
    return message;
}
