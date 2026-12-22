#pragma once
#include "Base.h"
#include "Building.h"

struct BuildingCost {
    int swamp = 0;
    int plains = 0;
};

class PlayerBase : public Base {
private:
    int swampResources;
    int plainsResources;
    bool hospitalResearched;
    bool weaponsmithResearched;
    bool armorsmithResearched;
public:
    PlayerBase(const std::string& name, BaseColor color);
    PlayerBase(const PlayerBase& other);
    std::unique_ptr<Base> clone() const override;

    void addSwampResource(int amount = 1);
    void addPlainsResource(int amount = 1);
    bool hasEnoughResources(int swamp, int plains) const;
    bool spendResources(int swamp, int plains);
    bool researchBuilding(BuildingType type);
    static BuildingCost getResearchCost(BuildingType type);
    static BuildingCost getBuildCost(BuildingType type);
    bool isBuildingResearched(BuildingType type) const;

    int getSwampResources() const;
    int getPlainsResources() const;
    bool isPlayerControlled() const override;
    void applyData(const BaseData& data) override;
    void print(std::ostream& os) const override;
};
