#pragma once

#include "Observer.h"

class IObservable {
public:
    virtual ~IObservable() = default;

    virtual void addObserver(IObserver* observer) = 0;
    virtual void removeObserver(IObserver* observer) = 0;
    virtual void notifyObservers(Event, int value = 0) = 0;
};