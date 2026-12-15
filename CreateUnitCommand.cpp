#include "CreateUnitCommand.h"
#include "GameFacade.h"

CreateUnitCommand::CreateUnitCommand(GameFacade& receiver, Base* base, UnitFactory* factory, int x, int y) : receiver(receiver), base(base), factory(factory), x(x), y(y) {}

bool CreateUnitCommand::execute() {
    if (receiver.createUnit(base, factory, x, y)) message = "Unit created";
    else message = "Unit could not be created";
    return false;
}

std::string CreateUnitCommand::getMessage() const {
    return message;
}
