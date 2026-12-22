#pragma once

#include <string>
#include <vector>
#include <memory>
#include <iosfwd>

#include "Observer.h"
#include "Observable.h"

class Unit;

enum class BaseColor {
    Red,
    Blue,
    Green,
    Yellow,
    Gray
};

class Base : public IObserver, public IObservable {
private:
    std::string name;
    BaseColor color;
    Unit* unit;
    bool destroyed;
    int maxUnits = 1;
    int currentUnitsCount = 0;
    std::vector<IObserver*> observers;
    void loseUnit(Unit* source);
    int healsUsed = 0;
    bool healedThisVisit = false;
    int powerSurgeTurns = 0;

public:
    static const int MAX_HEALS = 3;
    static const int POWER_SURGE_TURNS = 3;
    static const int POWER_SURGE_ACTIONS = 2;

    Base(const std::string& name, BaseColor color);
    ~Base() override;
    Base(const Base& other);
    virtual std::unique_ptr<Base> clone() const;
    Base& operator=(const Base& other) = delete;

    void addObserver(IObserver* observer) override;
    void removeObserver(IObserver* observer) override;
    void notifyObservers(Event, int value = 0) override;

    void setUnit(Unit* newUnit, bool announceCreation = true);
    void onEvent(Unit* unit, Event event, int value) override;

    const std::string& getName() const;
    BaseColor getColor() const;
    Unit* getUnit() const;
    bool isDestroyed() const;
    virtual bool isPlayerControlled() const;
    int getCurrentUnitsCount() const;
    int getMaxUnits() const;

    bool hasHealsLeft() const;
    bool canHeal() const;
    void registerHeal();
    void resetHealVisit();

    void startPowerSurge();
    void tickPowerSurge();
    bool isPowerSurgeActive() const;
    int getPowerSurgeTurns() const;
    int getActionsPerTurn() const;

    virtual void print(std::ostream& os) const;

    int getHealsUsed() const { return healsUsed; }
    bool wasHealedThisVisit() const { return healedThisVisit; }
    void restoreState(bool wasDestroyed, int usedHeals, bool healed, int surgeTurns);
};

std::ostream& operator<<(std::ostream& os, const Base& base);
