#pragma once
#include <string>
#include <vector>

#include "Building.h"

class Command;

struct HandleResult {
    bool handled = false;
    bool actionTaken = false;
    std::string message;
};

class Handler {
private:
    Handler* next = nullptr;

protected:
    virtual bool canHandle(const std::string& name) const = 0;
    virtual HandleResult process(const std::vector<std::string>& words) = 0;
    virtual std::string describe() const = 0;
    virtual bool isLogged() const { return true; }

    static std::vector<std::string> splitWords(const std::string& cmd);
    static bool parseNumber(const std::string& word, int& value);
    static bool parseBuildingType(const std::string& word, BuildingType& type);
    static HandleResult run(Command& command);
    static HandleResult reply(const std::string& message);

public:
    virtual ~Handler() = default;
    Handler* setNext(Handler* handler);
    HandleResult handle(const std::string& cmd);
    std::string getHelp() const;
    bool shouldLog(const std::string& cmd) const;
};
