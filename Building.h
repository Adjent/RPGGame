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

class Building : public IObserver {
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

    void onEvent(Unit* unit, Event, int value) override;
    void takeDamage(int damage);
    void destroy();

    bool isDestroyed() const;
    int getHealth() const;
    char getSymbol() const;
    BuildingType getType() const;
    Base* getOwnerBase() const;
    Unit* getOwnerUnit() const;
    bool isBonusApplied() const { return bonusApplied; }

    virtual std::unique_ptr<Building> clone(Base* base, Unit* unit) const = 0;
    virtual void print(std::ostream& os) const;

    void restoreState(int savedHealth, bool savedBonusApplied) {
        health = savedHealth;
        bonusApplied = savedBonusApplied;
    }
};

const char* buildingTypeToString(BuildingType type);
std::ostream& operator<<(std::ostream& os, const Building& building);
