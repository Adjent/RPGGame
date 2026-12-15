#include "MovementHandler.h"
#include "GameFacade.h"
#include "MoveCommand.h"
#include "Unit.h"

MovementHandler::MovementHandler(GameFacade& facade) : facade(facade) {}

bool MovementHandler::canHandle(const std::string& name) const {
    return name == "up" || name == "down" || name == "left" || name == "right";
}

HandleResult MovementHandler::process(const std::vector<std::string>& words) {
    if (words.size() != 1) return reply("Invalid argument. Usage: " + words[0]);
    Unit* player = facade.getPlayerUnit();

    if (player == nullptr || player->isDead()) return reply("You have no hero to move.");

    int newX = facade.getX(player);
    int newY = facade.getY(player);

    if (words[0] == "up") newY--;
    if (words[0] == "down") newY++;
    if (words[0] == "left") newX--;
    if (words[0] == "right") newX++;

    MoveCommand command(facade, player, newX, newY);
    return run(command);
}

std::string MovementHandler::describe() const {
    return "up / down / left / right - move your hero one cell\n";
}
