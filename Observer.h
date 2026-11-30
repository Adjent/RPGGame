#pragma once
class Unit;
enum class UnitEvent { Created, Damaged, Destroyed };

class IUnitObserver {
public:
    virtual ~IUnitObserver() = default;
    virtual void onUnitEvent(Unit* unit, UnitEvent event, int value) = 0;
};
