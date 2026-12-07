#include "Base.h"
#include "Unit.h"
#include "UnitFactory.h"
#include "GameField.h"
#include <iostream>
#include <algorithm>

Base::Base(const std::string& name, BaseColor color) : name(name), color(color), unit(nullptr), destroyed(false), maxUnits(1), currentUnitsCount(0) {}

Base::~Base() {
    if (!destroyed && !observers.empty()) {
        notifyObservers(UnitEvent::Destroyed);
    }
    if (unit != nullptr) unit->removeObserver(this);
}

std::unique_ptr<Base> Base::clone() const { return std::make_unique<Base>(*this); }

void Base::addObserver(IUnitObserver* observer) {
    if (observer && std::find(observers.begin(), observers.end(), observer) == observers.end()) observers.push_back(observer);
}
void Base::removeObserver(IUnitObserver* observer) {
    observers.erase(std::remove(observers.begin(), observers.end(), observer), observers.end());
}
void Base::notifyObservers(UnitEvent event, int value) {
    auto copy = observers;
    for (auto* observer : copy) {
        if (observer && std::find(observers.begin(), observers.end(), observer) != observers.end()) observer->onUnitEvent(unit, event, value);
    }
}

Base::Base(const Base& other)
    : name(other.name),
    color(other.color),
    unit(nullptr),
    destroyed(other.destroyed),
    maxUnits(other.maxUnits),
    currentUnitsCount(0) {
}

void Base::setUnit(Unit* newUnit, bool announceCreation) {
    if (destroyed || newUnit == nullptr || unit == newUnit)return;
    if (currentUnitsCount >= maxUnits)return;

    unit = newUnit;
    unit->addObserver(this);
    currentUnitsCount++;

    if (announceCreation) {
        std::cout << "Base " << name << " received its unit: " << unit->getType() << " #" << unit->getId() << "\n";
        unit->notifyObservers(UnitEvent::Created);
    }
}

void Base::onUnitEvent(Unit* source, UnitEvent event, int value) {
    if (source != unit)
        return;

    switch (event) {
    case UnitEvent::Created:
        std::cout << "Base " << name << ": unit created.\n";
        break;

    case UnitEvent::Damaged:
        std::cout << "Base " << name << ": its unit received " << value << " damage. HP: " << source->getHealthValue() << "\n";
        break;

    case UnitEvent::Destroyed:
        std::cout << "Base " << name << " has been destroyed!\n";
        color = BaseColor::Gray;
        destroyed = true;
        currentUnitsCount = 0;
        notifyObservers(UnitEvent::Destroyed);
        source->removeObserver(this);
        unit = nullptr;
        break;
    }
}

const std::string& Base::getName() const {
    return name;
}

BaseColor Base::getColor() const {
    return color;
}

Unit* Base::getUnit() const {
    return unit;
}

bool Base::isDestroyed() const {
    return destroyed;
}

bool Base::isPlayerControlled() const { return false; }

std::string Base::getColorName() const {
    switch (color) {
    case BaseColor::Red:    return "Red";
    case BaseColor::Blue:   return "Blue";
    case BaseColor::Green:  return "Green";
    case BaseColor::Yellow: return "Yellow";
    case BaseColor::Gray:   return "Gray";
    }
    return "Unknown";
}

int Base::getCurrentUnitsCount() const {
    return currentUnitsCount;
}

int Base::getMaxUnits() const {
    return maxUnits;
}

bool Base::createUnit(
    UnitFactory* factory,
    GameField& field,
    int x,
    int y
) {
    if (destroyed || factory == nullptr || currentUnitsCount >= maxUnits) return false;
    auto newUnit = factory->create();
    if (newUnit == nullptr)return false;
    Unit* newUnitPtr = newUnit.get();
    if (!field.addUnit(std::move(newUnit), x, y))return false;
    setUnit(newUnitPtr);
    return unit == newUnitPtr;
}