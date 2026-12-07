#include "Armorsmith.h"
#include "Unit.h"

Armorsmith::Armorsmith(Base* base, Unit* unit, bool applyInitialBonus) : Building(BuildingType::Armorsmith, base, unit) {
    if (applyInitialBonus)activateBonus();
}

void Armorsmith::applyBonus() {
    if (getOwnerUnit())getOwnerUnit()->increaseArmor(5);
}

void Armorsmith::removeBonus() {
    if (getOwnerUnit())getOwnerUnit()->reduceArmor(5);
}

Armorsmith::~Armorsmith() {
    deactivateBonus();
}

std::unique_ptr<Building> Armorsmith::clone(Base* base, Unit* unit) const {
    auto result = std::make_unique<Armorsmith>(base, unit, false);
    copyStateTo(*result);
    return result;
}
