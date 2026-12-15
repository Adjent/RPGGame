#include "HealCommand.h"
#include "GameFacade.h"

HealCommand::HealCommand(GameFacade& receiver, Base* base) : receiver(receiver), base(base) {}

bool HealCommand::execute() {
    int restored = receiver.heal(base);

    if (restored > 0)message = "You healed at your base. Restored HP: " + std::to_string(restored) + "\nPower surge activated!";
    else message = "Nothing to heal here";
    return false;
}

std::string HealCommand::getMessage() const {
    return message;
}
