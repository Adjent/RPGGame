#pragma once
class Unit;
enum class Event { Created, Damaged, Destroyed, Removed};

class IObserver {
public:
    virtual ~IObserver() = default;
    virtual void onEvent(Unit* unit, Event event, int value) = 0;
};
