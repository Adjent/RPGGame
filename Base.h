#pragma once
#include <string>
#include "Observer.h"
#include "Observable.h"
#include <vector>
#include <memory>

class Unit;
class GameField;
class UnitFactory;

enum class BaseColor {
    Red,
    Blue,
    Green,
    Yellow,
    Gray
};

class Base : public IUnitObserver, public IObservable {
private:
    std::string name;
    BaseColor color;
    Unit* unit;
    bool destroyed;
    int maxUnits = 1;
    int currentUnitsCount = 0;
    std::vector<IUnitObserver*> observers;

public:
    Base(const std::string& name, BaseColor color);
    ~Base() override;

    Base(const Base& other);
    virtual std::unique_ptr<Base> clone() const;

    void addObserver(IUnitObserver* observer) override;
    void removeObserver(IUnitObserver* observer) override;
    void notifyObservers(UnitEvent event, int value = 0) override;
    Base& operator=(const Base& other) = delete;

    void setUnit(Unit* newUnit, bool announceCreation = true);

    void onUnitEvent(Unit* unit, UnitEvent event, int value) override;

    const std::string& getName() const;
    BaseColor getColor() const;
    std::string getColorName() const;
    Unit* getUnit() const;
    bool isDestroyed() const;
    virtual bool isPlayerControlled() const;
    int getCurrentUnitsCount() const;
    int getMaxUnits() const;
    bool createUnit(
        UnitFactory* factory,
        GameField& field,
        int x,
        int y
    );
};
