#include "Building.h"
#include "BuildingData.h"
#include "Base.h"
#include "Unit.h"

Building::Building(BuildingType t, Base* b, Unit* u) : type(t), ownerBase(b), ownerUnit(u),health(200), destroyed(false), bonusApplied(false) {
    if (ownerBase)ownerBase->addObserver(this);
}

Building::~Building() {
    if (ownerBase)ownerBase->removeObserver(this);
}

void Building::deactivateBonus() {
    if (bonusApplied) {
        removeBonus();
        bonusApplied = false;
    }
}

void Building::onEvent(Unit* unit, Event event, int) {
    if (unit == ownerUnit && event == Event::Destroyed) {
        destroyed = true;
        health = 0;
        deactivateBonus();
        if (ownerBase) {
            ownerBase->removeObserver(this);
            ownerBase = nullptr;
        }
    }
}
void Building::takeDamage(int damage) {
    if (destroyed || damage <= 0)return;
    health -= damage;
    if (health <= 0)destroy();
}

void Building::destroy() {
    if (destroyed)return;
    destroyed = true;
    health = 0;
    deactivateBonus();
    if (ownerBase) {
        ownerBase->removeObserver(this);
        ownerBase = nullptr;
    }
}
bool Building::isDestroyed() const {
    return destroyed;
}

int Building::getHealth() const {
    return health;
}

char Building::getSymbol() const {
    switch (type) {
    case BuildingType::Hospital:
        return 'H';

    case BuildingType::Weaponsmith:
        return 'W';

    case BuildingType::Armorsmith:
        return 'A';
    }

    return '?';
}

BuildingType Building::getType() const {
    return type;
}

Base* Building::getOwnerBase() const {
    return ownerBase;
}

Unit* Building::getOwnerUnit() const {
    return ownerUnit;
}

void Building::activateBonus() {
    if (!bonusApplied && !destroyed) {
        applyBonus();
        bonusApplied = true;
    }
}

void Building::copyStateTo(Building& building) const {
    building.health = health;
    building.bonusApplied = bonusApplied;

    if (destroyed)building.destroy();
}

const char* buildingTypeToString(BuildingType type) {
    switch (type) {
    case BuildingType::Hospital:
        return "Hospital";

    case BuildingType::Weaponsmith:
        return "Weaponsmith";

    case BuildingType::Armorsmith:
        return "Armorsmith";
    }

    return "Unknown";
}

void Building::applyData(const BuildingData& data) {
    health = data.health;
    bonusApplied = data.bonusApplied;
}

void Building::print(std::ostream& os) const {
    os << buildingTypeToString(type) << " building (HP " << health << ")";
}

std::ostream& operator<<(std::ostream& os, const Building& building) {
    building.print(os);
    return os;
}
