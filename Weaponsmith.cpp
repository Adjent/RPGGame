#include "Weaponsmith.h"
#include "Unit.h"

Weaponsmith::Weaponsmith(Base* base, Unit* unit, bool applyInitialBonus) : Building(BuildingType::Weaponsmith, base, unit) {
    if (applyInitialBonus)activateBonus();
}

void Weaponsmith::applyBonus() {
    if (getOwnerUnit())getOwnerUnit()->increaseAttack(5);
}

void Weaponsmith::removeBonus() {
    if (getOwnerUnit())getOwnerUnit()->decreaseAttack(5);
}

Weaponsmith::~Weaponsmith() {
    deactivateBonus();
}

std::unique_ptr<Building> Weaponsmith::clone(Base* base, Unit* unit) const {
    auto result = std::make_unique<Weaponsmith>(base, unit, false);
    copyStateTo(*result);
    return result;
}
