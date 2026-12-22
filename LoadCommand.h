#pragma once
#include <string>

#include "Command.h"

class GameFacade;

class LoadCommand : public Command {
private:
    GameFacade& receiver;
    std::string filename;
    std::string message;

public:
    LoadCommand(GameFacade& receiver, const std::string& filename);
    bool execute() override;
    std::string getMessage() const override;
};
