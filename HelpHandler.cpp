#include "HelpHandler.h"

bool HelpHandler::canHandle(const std::string& name) const {
    return name == "help" || name == "?";
}

HandleResult HelpHandler::process(const std::vector<std::string>& words) {
    if (words.size() != 1) return reply("Invalid argument. Usage: help");
    return reply("Commands:\n" + getHelp());
}

std::string HelpHandler::describe() const {
    return "help - show this list of commands\n"
        "exit - leave the game\n";
}
