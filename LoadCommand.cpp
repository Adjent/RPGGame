#include "LoadCommand.h"
#include "GameFacade.h"

LoadCommand::LoadCommand(GameFacade& receiver, const std::string& filename) : receiver(receiver), filename(filename) {}

bool LoadCommand::execute() {
    receiver.loadGame(filename, message);
    return false;
}

std::string LoadCommand::getMessage() const {
    return message;
}
