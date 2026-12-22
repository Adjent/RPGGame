#pragma once
#include <string>

#include "Command.h"

class GameFacade;

class SaveCommand : public Command {
private:
    GameFacade& receiver;
    std::string filename;
    std::string message;

public:
    SaveCommand(GameFacade& receiver, const std::string& filename);
    bool execute() override;
    std::string getMessage() const override;
};
