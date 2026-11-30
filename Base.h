
#pragma once
#include <string>
#include "Observer.h"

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

class Base : public IUnitObserver {
private:
    std::string name;
    BaseColor color;
    Unit* unit;
    bool destroyed;
    int maxUnits = 1;
    int currentUnitsCount = 0;

public:
    Base(const std::string& name, BaseColor color);
    ~Base() override;

    Base(const Base& other);
    Base& operator=(const Base& other) = delete;

    void setUnit(Unit* newUnit, bool announceCreation = true);

    void onUnitEvent(Unit* unit, UnitEvent event, int value) override;

    const std::string& getName() const;
    BaseColor getColor() const;
    std::string getColorName() const;
    Unit* getUnit() const;
    bool isDestroyed() const;
    int getCurrentUnitsCount() const;
    int getMaxUnits() const;
    bool createUnit(
        UnitFactory* factory,
        GameField& field,
        int x,
        int y
    );
};
