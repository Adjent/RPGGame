#include "PlayerBase.h"

PlayerBase::PlayerBase(const std::string& name, BaseColor color)
    : Base(name, color),
    swampResources(0),
    plainsResources(0),
    hospitalResearched(false),
    weaponsmithResearched(false),
    armorsmithResearched(false) {
}

PlayerBase::PlayerBase(const PlayerBase& other)
    : Base(other),
    swampResources(other.swampResources),
    plainsResources(other.plainsResources),
    hospitalResearched(other.hospitalResearched),
    weaponsmithResearched(other.weaponsmithResearched),
    armorsmithResearched(other.armorsmithResearched) {
}

std::unique_ptr<Base> PlayerBase::clone() const {
    return std::make_unique<PlayerBase>(*this);
}

void PlayerBase::addSwampResource(int amount) {
    if (amount > 0) swampResources += amount;
}

void PlayerBase::addPlainsResource(int amount) {
    if (amount > 0) plainsResources += amount;
}

bool PlayerBase::hasEnoughResources(int swamp, int plains) const {
    return swamp >= 0 && plains >= 0 && swampResources >= swamp && plainsResources >= plains;
}

bool PlayerBase::spendResources(int swamp, int plains) {
    if (!hasEnoughResources(swamp, plains)) return false;
    swampResources -= swamp;
    plainsResources -= plains;
    return true;
}

bool PlayerBase::researchBuilding(BuildingType type) {
    if (isBuildingResearched(type)) return false;

    int swampCost = 0;
    int plainsCost = 0;

    switch (type) {
    case BuildingType::Armorsmith:
        swampCost = 2;
        break;
    case BuildingType::Weaponsmith:
        plainsCost = 2;
        break;
    case BuildingType::Hospital:
        swampCost = 1;
        plainsCost = 1;
        break;
    }

    if (!spendResources(swampCost, plainsCost)) return false;

    switch (type) {
    case BuildingType::Hospital: hospitalResearched = true; break;
    case BuildingType::Weaponsmith: weaponsmithResearched = true; break;
    case BuildingType::Armorsmith: armorsmithResearched = true; break;
    }
    return true;
}

bool PlayerBase::isBuildingResearched(BuildingType type) const {
    switch (type) {
    case BuildingType::Hospital: return hospitalResearched;
    case BuildingType::Weaponsmith: return weaponsmithResearched;
    case BuildingType::Armorsmith: return armorsmithResearched;
    }
    return false;
}

int PlayerBase::getSwampResources() const { return swampResources; }
int PlayerBase::getPlainsResources() const { return plainsResources; }
bool PlayerBase::isPlayerControlled() const { return true; }
