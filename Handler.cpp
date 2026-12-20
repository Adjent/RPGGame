#include <cctype>
#include <sstream>

#include "Handler.h"
#include "Command.h"

std::vector<std::string> Handler::splitWords(const std::string& cmd) {
    std::vector<std::string> words;
    std::istringstream input(cmd);
    std::string word;
    while (input >> word) {
        for (char& symbol : word) {
            symbol = static_cast<char>(std::tolower(static_cast<unsigned char>(symbol)));
        }
        words.push_back(word);
    }
    return words;
}

bool Handler::parseNumber(const std::string& word, int& value) {
    if (word.empty() || word.size() > 9) return false;
    for (char symbol : word) if (!std::isdigit(static_cast<unsigned char>(symbol))) return false;
    value = std::stoi(word);
    return true;
}

bool Handler::parseBuildingType(const std::string& word, BuildingType& type) {
    if (word == "hospital") {
        type = BuildingType::Hospital;
    }
    else if (word == "weaponsmith") {
        type = BuildingType::Weaponsmith;
    }
    else if (word == "armorsmith") {
        type = BuildingType::Armorsmith;
    }
    else {
        return false;
    }
    return true;
}

HandleResult Handler::run(Command& command) {
    HandleResult result;
    result.handled = true;
    result.actionTaken = command.execute();
    result.message = command.getMessage();
    return result;
}

HandleResult Handler::reply(const std::string& message) {
    HandleResult result;
    result.handled = true;
    result.message = message;
    return result;
}

Handler* Handler::setNext(Handler* handler) {
    next = handler;
    return handler;
}

HandleResult Handler::handle(const std::string& cmd) {
    std::vector<std::string> words = splitWords(cmd);

    if (words.empty()) {
        HandleResult result;
        result.message = "Empty command. Type 'help' for the list of commands.";
        return result;
    }
    if (canHandle(words[0])) return process(words);
    if (next != nullptr) return next->handle(cmd);
    HandleResult result;
    result.message = "Unknown command: '" + words[0] + "'. Type 'help' for the list of commands.";
    return result;
}

std::string Handler::getHelp() const {
    std::string help = describe();
    if (next != nullptr) help += next->getHelp();
    return help;
}

bool Handler::shouldLog(const std::string& cmd) const {
    std::vector<std::string> words = splitWords(cmd);
    if (words.empty()) return false;
    if (canHandle(words[0])) return isLogged();
    if (next != nullptr) return next->shouldLog(cmd);
    return true;
}