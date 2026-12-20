#include "LogHandler.h"
#include "GameFacade.h"

LogHandler::LogHandler(GameFacade& facade) : facade(facade) {}

bool LogHandler::canHandle(const std::string& name) const {
    return name == "set_logger" || name == "set_format" || name == "clear_log";
}

HandleResult LogHandler::process(const std::vector<std::string>& words) {
    std::string message;
    if (words[0] == "clear_log") {
        if (words.size() != 1) return reply("Invalid argument. Usage: clear_log");
        facade.clearLog(message);
        return reply(message);
    }

    if (words[0] == "set_format") {
        if (words.size() != 2) return reply("Invalid argument. Usage: set_format <text|json|csv>");
        facade.setLogFormat(words[1], message);
        return reply(message);
    }

    bool needsFile = words.size() >= 2 && words[1] == "file";
    if (words.size() < 2 || words.size() != (needsFile ? 3u : 2u)) {
        return reply("Invalid argument. Usage: set_logger <console|null> or set_logger file <name>");
    }
    facade.setLogger(words[1], needsFile ? words[2] : "", message);
    return reply(message);
}

bool LogHandler::isLogged() const {
    return false;
}

std::string LogHandler::describe() const {
    return "set_logger <console|null> / set_logger file <name> - choose where the log goes (a name without extension gets .txt/.json/.csv by the format)\n"
        "set_format <text|json|csv> - choose the log format\n"
        "clear_log - delete all records from the current log file\n";
}
