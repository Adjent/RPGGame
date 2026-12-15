#include "ProduceUnitCommand.h"
#include "GameFacade.h"

ProduceUnitCommand::ProduceUnitCommand(GameFacade& receiver, Base* base, UnitFactory* factory) : receiver(receiver), base(base), factory(factory) {}

bool ProduceUnitCommand::execute() {
    receiver.produceUnit(base, factory, message);
    return false;
}

std::string ProduceUnitCommand::getMessage() const {
    return message;
}
