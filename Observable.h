#pragma once

#include "Observer.h"

class IObservable {
public:
    virtual ~IObservable() = default;

    virtual void addObserver(IUnitObserver* observer) = 0;
    virtual void removeObserver(IUnitObserver* observer) = 0;
    virtual void notifyObservers(UnitEvent event, int value = 0) = 0;
};