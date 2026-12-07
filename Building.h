#pragma once

#include <memory>
#include "Observer.h"

enum class BuildingType {
    Hospital,
    Weaponsmith,
    Armorsmith
};

class Base;
class Unit;

class Building : public IUnitObserver {
private:
    BuildingType type;
    Base* ownerBase;
    Unit* ownerUnit;

    int health;
    bool destroyed;
    bool bonusApplied;

protected:
    Building(BuildingType type, Base* base, Unit* unit);
    virtual void applyBonus() = 0;
    virtual void removeBonus() = 0;
    void activateBonus();
    void deactivateBonus();
    void copyStateTo(Building& building) const;

public:
    virtual ~Building();
    Building(const Building&) = delete;
    Building& operator=(const Building&) = delete;

    void onUnitEvent(Unit* unit, UnitEvent event, int value) override;
    void takeDamage(int damage);
    void destroy();

    bool isDestroyed() const;
    int getHealth() const;
    char getSymbol() const;
    BuildingType getType() const;
    Base* getOwnerBase() const;
    Unit* getOwnerUnit() const;

    virtual std::unique_ptr<Building> clone(Base* base, Unit* unit) const = 0;
};

const char* buildingTypeToString(BuildingType type);
