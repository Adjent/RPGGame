#include <cmath>
#include <algorithm>
#include <string>

#include "Unit.h"
#include "GameField.h"
#include "Building.h"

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
    isInSwamp(other.isInSwamp) {}

Unit::~Unit() {
    if (!destructionNotified) {
        notifyObservers(UnitEvent::Destroyed);
        destructionNotified = true;
    }
}

void Unit::addObserver(IUnitObserver* observer) {
    if (observer && std::find(observers.begin(), observers.end(), observer) == observers.end())
        observers.push_back(observer);
}

void Unit::removeObserver(IUnitObserver* observer) {
    observers.erase(std::remove(observers.begin(), observers.end(), observer), observers.end());
}

void Unit::notifyObservers(UnitEvent event, int value) {
    std::vector<IUnitObserver*> currentObservers = observers;
    for (IUnitObserver* observer : currentObservers) {
        if (observer && std::find(observers.begin(), observers.end(), observer) != observers.end())
            observer->onUnitEvent(this, event, value);
    }
}

void Unit::reduceArmor(int amount) {
    armor.decrease(amount);
}

bool Unit::attackTarget(Unit* target, GameField* field) {
    if (!target || !field || target->isDead() || isDead())return false;

    int distance = std::abs(field->getX(this) - field->getX(target)) + std::abs(field->getY(this) - field->getY(target));
    if (distance > attack.getRange()) {
        std::cout << getType() << " #" << id << " can't hit " << target->getType() << " #" << target->getId() << " too far (Current distance: " << distance << ", Max range: " << attack.getRange() << ")\n";
        return false;
    }

    int targetX = field->getX(target);
    int targetY = field->getY(target);
    const Terrain* targetTerrain = field->getTerrainAt(targetX, targetY);
    bool ignoreArmor = targetTerrain != nullptr && targetTerrain->ignoresArmor();
    target->takeDamage(attack.getValue(), true, ignoreArmor);
    return true;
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
    notifyObservers(UnitEvent::Damaged, finalDamage);

    if (isDead() && !destructionNotified) {
        notifyObservers(UnitEvent::Destroyed);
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

bool Unit::move(GameField* field, int newX, int newY) {
    if (!field || isDead())
        return false;

    if (newX < 0 || newX >= field->getWidth() ||
        newY < 0 || newY >= field->getHeight()) {
        return false;
    }

    if (field->getUnitAt(newX, newY) != nullptr)
        return false;

    return field->updatePosition(this, newX, newY);
}

int Unit::heal(int amount) {
    if (amount <= 0 || isDead())
        return 0;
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

bool Unit::attackBuilding(Building* building, GameField* field) {
    if (!building || !field || building->isDestroyed() || isDead())
        return false;

    int distance = std::abs(field->getX(this) - field->getX(building)) + std::abs(field->getY(this) - field->getY(building));
    if (distance > attack.getRange()) {
        std::cout << getType() << " #" << id << " can't hit " << buildingTypeToString(building->getType()) << " building (Current distance: " << distance << ", Max range: " << attack.getRange() << ")\n";
        return false;
    }
    building->takeDamage(attack.getValue());
    std::cout << getType() << " #" << id << " attacks " << buildingTypeToString(building->getType()) << " building!\n" << buildingTypeToString(building->getType()) << " building remaining HP: " << building->getHealth() << '\n';

    return true;
}