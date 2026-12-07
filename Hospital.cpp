#include "Hospital.h"
#include "Unit.h"

Hospital::Hospital(Base* base, Unit* unit, bool applyInitialBonus) : Building(BuildingType::Hospital, base, unit) {
    if (applyInitialBonus)activateBonus();
}

void Hospital::applyBonus() {
    if (getOwnerUnit())getOwnerUnit()->increaseMaxHealth(10);
}

void Hospital::removeBonus() {
    if (getOwnerUnit())getOwnerUnit()->decreaseMaxHealth(10);
}

Hospital::~Hospital() {
    deactivateBonus();
}

std::unique_ptr<Building> Hospital::clone(Base* base, Unit* unit) const {
    auto result = std::make_unique<Hospital>(base, unit, false);
    copyStateTo(*result);
    return result;
}
