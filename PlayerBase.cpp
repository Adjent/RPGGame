#include <ostream>

#include "PlayerBase.h"
#include "BaseData.h"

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

    BuildingCost cost = getResearchCost(type);

    if (!spendResources(cost.swamp, cost.plains)) return false;

    switch (type) {
    case BuildingType::Hospital: hospitalResearched = true; break;
    case BuildingType::Weaponsmith: weaponsmithResearched = true; break;
    case BuildingType::Armorsmith: armorsmithResearched = true; break;
    }
    return true;
}

BuildingCost PlayerBase::getResearchCost(BuildingType type) {
    BuildingCost cost;

    switch (type) {
    case BuildingType::Armorsmith:
        cost.swamp = 2;
        break;
    case BuildingType::Weaponsmith:
        cost.plains = 2;
        break;
    case BuildingType::Hospital:
        cost.swamp = 1;
        cost.plains = 1;
        break;
    }
    return cost;
}

BuildingCost PlayerBase::getBuildCost(BuildingType type) {
    BuildingCost cost;

    switch (type) {
    case BuildingType::Armorsmith:
        cost.swamp = 5;
        break;
    case BuildingType::Weaponsmith:
        cost.plains = 5;
        break;
    case BuildingType::Hospital:
        cost.swamp = 2;
        cost.plains = 2;
        break;
    }
    return cost;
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

void PlayerBase::applyData(const BaseData& data) {
    Base::applyData(data);

    swampResources = data.swampResources;
    plainsResources = data.plainsResources;
    hospitalResearched = false;
    weaponsmithResearched = false;
    armorsmithResearched = false;

    for (const std::string& name : data.researched) {
        if (name == buildingTypeToString(BuildingType::Hospital)) hospitalResearched = true;
        else if (name == buildingTypeToString(BuildingType::Weaponsmith)) weaponsmithResearched = true;
        else if (name == buildingTypeToString(BuildingType::Armorsmith)) armorsmithResearched = true;
    }
}

void PlayerBase::print(std::ostream& os) const {
    Base::print(os);
    os << " swamp=" << swampResources << " plains=" << plainsResources;
}