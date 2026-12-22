#include <iostream>
#include <algorithm>

#include "Base.h"
#include "Unit.h"
#include "BaseData.h"

Base::Base(const std::string& name, BaseColor color) : name(name), color(color), unit(nullptr), destroyed(false), maxUnits(1), currentUnitsCount(0) {}

Base::~Base() {
    if (!destroyed && !observers.empty()) {
        notifyObservers(Event::Destroyed);
    }
    if (unit != nullptr) unit->removeObserver(this);
}

std::unique_ptr<Base> Base::clone() const { return std::make_unique<Base>(*this); }

void Base::addObserver(IObserver* observer) {
    if (observer && std::find(observers.begin(), observers.end(), observer) == observers.end()) observers.push_back(observer);
}
void Base::removeObserver(IObserver* observer) {
    observers.erase(std::remove(observers.begin(), observers.end(), observer), observers.end());
}
void Base::notifyObservers(Event event, int value) {
    auto copy = observers;
    for (auto* observer : copy) {
        if (observer && std::find(observers.begin(), observers.end(), observer) != observers.end()) observer->onEvent(unit, event, value);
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
        unit->notifyObservers(Event::Created);
    }
}

void Base::onEvent(Unit* source, Event event, int value) {
    if (source != unit)
        return;

    switch (event) {
    case Event::Created:
        std::cout << "Base " << name << ": unit created.\n";
        break;

    case Event::Damaged:
        std::cout << "Base " << name << ": its unit received " << value << " damage. HP: " << source->getHealthValue() << "\n";
        break;

    case Event::Destroyed:
        std::cout << "Base " << name << " has been destroyed!\n";
        loseUnit(source);
        break;

    case Event::Removed:
        loseUnit(source);
        break;
    }
}

void Base::loseUnit(Unit* source) {
    color = BaseColor::Gray;
    destroyed = true;
    currentUnitsCount = 0;
    notifyObservers(Event::Destroyed);
    source->removeObserver(this);
    unit = nullptr;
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

int Base::getCurrentUnitsCount() const {
    return currentUnitsCount;
}

int Base::getMaxUnits() const {
    return maxUnits;
}

bool Base::hasHealsLeft() const {
    return healsUsed < MAX_HEALS;
}

bool Base::canHeal() const {
    return hasHealsLeft() && !healedThisVisit;
}

void Base::registerHeal() {
    healsUsed++;
    healedThisVisit = true;
}

void Base::resetHealVisit() {
    healedThisVisit = false;
}

void Base::startPowerSurge() {
    powerSurgeTurns = POWER_SURGE_TURNS;
}

void Base::tickPowerSurge() {
    if (powerSurgeTurns > 0) --powerSurgeTurns;
}

bool Base::isPowerSurgeActive() const {
    return powerSurgeTurns > 0;
}

int Base::getPowerSurgeTurns() const {
    return powerSurgeTurns;
}

int Base::getActionsPerTurn() const {
    return isPowerSurgeActive() ? POWER_SURGE_ACTIONS : 1;
}

static const char* baseColorToString(BaseColor color) {
    switch (color) {
    case BaseColor::Red: return "Red";
    case BaseColor::Blue: return "Blue";
    case BaseColor::Green: return "Green";
    case BaseColor::Yellow: return "Yellow";
    case BaseColor::Gray: return "Gray";
    }
    return "Unknown";
}

void Base::print(std::ostream& os) const {
    os << "Base " << name << " [" << baseColorToString(color) << ", ";
    if (destroyed) os << "destroyed]";
    else os << "units " << currentUnitsCount << "/" << maxUnits << "]";
}

std::ostream& operator<<(std::ostream& os, const Base& base) {
    base.print(os);
    return os;
}

void Base::applyData(const BaseData& data) {
    destroyed = data.destroyed;
    healsUsed = data.healsUsed;
    healedThisVisit = data.healedThisVisit;
    powerSurgeTurns = data.powerSurgeTurns;
}