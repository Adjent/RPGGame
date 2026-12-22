#include "SaveHandler.h"
#include "SaveCommand.h"

SaveHandler::SaveHandler(GameFacade& facade) : facade(facade) {}

bool SaveHandler::canHandle(const std::string& name) const {
    return name == "save";
}

HandleResult SaveHandler::process(const std::vector<std::string>& words) {
    if (words.size() != 2) return reply("Invalid argument. Usage: save <filename>");
    SaveCommand command(facade, words[1]);
    return run(command);
}

std::string SaveHandler::describe() const {
    return "save <filename> - save the game\n";
}
