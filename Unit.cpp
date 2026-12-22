#include <cmath>
#include <algorithm>

#include "Unit.h"
#include "GameField.h"

Unit::Unit(int id, int h, int a, int atkDmg, int atkRange) : id(id), health(h), armor(a), attack(atkDmg, atkRange), isCursed(false), isBleeding(false), destructionNotified(false) {
}

Unit::Unit(const Unit& other)
    : id(other.id),
    health(other.health),
    armor(other.armor),
    attack(other.attack),
    isCursed(other.isCursed),
    isBleeding(other.isBleeding),
    destructionNotified(false),
    isInSwamp(other.isInSwamp),
    currentOrder(other.currentOrder),
    actionPoints(other.actionPoints) {
}

Unit::~Unit() {
    if (!destructionNotified) {
        notifyObservers(Event::Removed);
        destructionNotified = true;
    }
}

void Unit::addObserver(IObserver* observer) {
    if (observer && std::find(observers.begin(), observers.end(), observer) == observers.end())
        observers.push_back(observer);
}

void Unit::removeObserver(IObserver* observer) {
    observers.erase(std::remove(observers.begin(), observers.end(), observer), observers.end());
}

void Unit::notifyObservers(Event event, int value) {
    std::vector<IObserver*> currentObservers = observers;
    for (IObserver* observer : currentObservers) {
        if (observer && std::find(observers.begin(), observers.end(), observer) != observers.end())
            observer->onEvent(this, event, value);
    }
}

void Unit::reduceArmor(int amount) {
    armor.decrease(amount);
}

void Unit::takeDamage(int rawDamage, bool applyCurse, bool ignoreArmor) {
    if (isDead())
        return;

    if (applyCurse && isCursed) {
        rawDamage += 5;
        isCursed = false;
    }

    int finalDamage = (ignoreArmor || isInSwamp) ? rawDamage : armor.reduceDamage(rawDamage);
    health.decrease(finalDamage);
    notifyObservers(Event::Damaged, finalDamage);

    if (isDead() && !destructionNotified) {
        notifyObservers(Event::Destroyed);
        destructionNotified = true;
    }
}

void Unit::printInfo() const {
    std::cout << getType() << " #" << id
        << " [HP: " << getHealthValue()
        << ", Armor: " << getArmorValue()
        << ", Attack: " << getAttackValue()
        << ", AttackRange: " << attack.getRange() << "]\n";
}

MoveResult Unit::move(GameField* field, int newX, int newY) {
    if (!field || isDead()) return {};
    return field->getMediator().moveUnit(*field, this, newX, newY);
}

int Unit::heal(int amount) {
    if (amount <= 0 || isDead()) return 0;
    int oldHealth = health.getValue();
    health.increase(amount);
    return health.getValue() - oldHealth;
}

void Unit::increaseArmor(int amount) {
    armor.increase(amount);
}

void Unit::increaseAttack(int amount) {
    attack.increaseDamage(amount);
}

void Unit::decreaseAttack(int amount) { 
    attack.decreaseDamage(amount); 
}

void Unit::increaseMaxHealth(int amount) { 
    health.increaseMaxAndCurrent(amount);
}

void Unit::decreaseMaxHealth(int amount) { 
    health.decreaseMaxAndCurrent(amount); 
}

std::ostream& operator<<(std::ostream& os, const Unit& unit) {
    return os << unit.getType() << " (ID=" << unit.getId() << ", HP " << unit.getHealthValue() << "/" << unit.getMaxHealthValue() << ")";
}