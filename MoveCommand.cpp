#include "MoveCommand.h"
#include "GameFacade.h"

MoveCommand::MoveCommand(GameFacade& receiver, Unit* unit, int newX, int newY) : receiver(receiver), unit(unit), newX(newX), newY(newY) {}

bool MoveCommand::execute() {
    MoveResult moved = receiver.moveUnit(unit, newX, newY);

    if (!moved.success) {
        message = "Movement blocked!";
        return false;
    }
    message = moved.message;
    return true;
}

std::string MoveCommand::getMessage() const {
    return message;
}
