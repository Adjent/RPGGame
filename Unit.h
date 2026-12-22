#pragma once

#include <string>
#include <iostream>
#include <memory>
#include <vector>

#include "Health.h"
#include "Attack.h"
#include "Armor.h"
#include "Observer.h"
#include "Observable.h"
#include "MoveResult.h"
#include "UnitOrder.h"

class GameField;
class Building;

class Unit : public IObservable {
private:
    int id;

protected:
    Health health;
    Armor armor;
    Attack attack;
    bool isCursed;
    bool isBleeding;
    bool destructionNotified;
    std::vector<IObserver*> observers;
    bool isInSwamp = false;
    UnitOrder currentOrder = UnitOrder::None;
    int actionPoints = 0;

public:
    Unit(int id, int h, int a, int atkDmg, int atkRange);
    virtual ~Unit();
    Unit(const Unit& other);

    int getRange() const { return attack.getRange(); }
    int getId() const { return id; }
    int getHealthValue() const { return health.getValue(); }
    int getArmorValue() const { return isInSwamp ? 0 : armor.getValue(); }
    int getAttackValue() const { return attack.getValue(); }
    bool getBleedingStatus() const { return isBleeding; }
    bool getCursedStatus() const { return isCursed; }
    int getMaxHealthValue() const { return health.getMaxValue(); }
    int getBaseArmorValue() const { return armor.getValue(); }
    bool getSwampStatus() const { return isInSwamp; }
    UnitOrder getCurrentOrder() const { return currentOrder; }
    int getActionPoints() const { return actionPoints; }

    void spendActionPoint() { if (actionPoints > 0) --actionPoints; }

    void setInSwamp(bool value) { isInSwamp = value; }
    void setId(int newId) { id = newId; }
    void setCurrentOrder(UnitOrder order) { currentOrder = order; }
    void setActionPoints(int points) { actionPoints = points; }

    bool isDead() const { return health.isZero(); }
    void applyCurse() { isCursed = true; }
    void applyBleeding() { isBleeding = true; }
    

    void addObserver(IObserver* observer) override;
    void removeObserver(IObserver* observer) override;
    void notifyObservers(Event event, int value = 0) override;

    virtual MoveResult move(GameField* field, int newX, int newY);
    virtual void onHit(Unit* target, bool ignoredArmor) {}
    virtual void takeDamage(int rawDamage, bool applyCurse = true, bool ignoreArmor = false);
   

    virtual std::unique_ptr<Unit> clone() const = 0;
    virtual std::string getType() const = 0;
    virtual char getSymbol() const = 0;
    virtual void printInfo() const;

    int heal(int amount);
    void increaseArmor(int amount);
    void reduceArmor(int amount);
    void increaseAttack(int amount);
    void decreaseAttack(int amount);
    void increaseMaxHealth(int amount);
    void decreaseMaxHealth(int amount);
};

std::ostream& operator<<(std::ostream& os, const Unit& unit);
