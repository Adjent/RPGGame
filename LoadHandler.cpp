#include "LoadHandler.h"
#include "LoadCommand.h"

LoadHandler::LoadHandler(GameFacade& facade) : facade(facade) {}

bool LoadHandler::canHandle(const std::string& name) const {
    return name == "load";
}

HandleResult LoadHandler::process(const std::vector<std::string>& words) {
    if (words.size() != 2) return reply("Invalid argument. Usage: load <filename>");
    LoadCommand command(facade, words[1]);
    return run(command);
}

std::string LoadHandler::describe() const {
    return "load <filename> - load the game\n";
}
