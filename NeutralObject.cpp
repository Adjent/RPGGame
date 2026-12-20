#include <iostream>
#include "NeutralObject.h"
#include "Unit.h"

std::string HealingObject::apply(Unit* unit) {
    if (unit == nullptr)
        return"";

    int oldHealth = unit->getHealthValue();

    int healAmount = unit->getMaxHealthValue() * 10 / 100;
    unit->heal(healAmount);

    int restored = unit->getHealthValue() - oldHealth;

    return "Healing potion restored " + std::to_string(restored) + " HP. Current health: " + std::to_string(unit->getHealthValue()) + "/" + std::to_string(unit->getMaxHealthValue()) + " HP.";
}

std::unique_ptr<NeutralObject> HealingObject::clone() const {
    return std::make_unique<HealingObject>(*this);
}

std::string HealingObject::getSymbol() const {
    return "0";
}


std::string TrapObject::apply(Unit* unit) {
    if (unit == nullptr)
        return"";

    int oldHealth = unit->getHealthValue();

    unit->takeDamage(10, false);

    int damage = oldHealth - unit->getHealthValue();

    return "Trap activated! Unit received " + std::to_string(damage) + " damage. Current health: " + std::to_string(unit->getHealthValue()) + "/" + std::to_string(unit->getMaxHealthValue()) + ".";
}

std::unique_ptr<NeutralObject> TrapObject::clone() const {
    return std::make_unique<TrapObject>(*this);
}

std::string TrapObject::getSymbol() const {
    return "X";
}

std::string ArmorUpgradeObject::apply(Unit* unit) {
    if (unit == nullptr)
        return"";

    int oldArmor = unit->getArmorValue();

    unit->increaseArmor(3);

    int increased = unit->getArmorValue() - oldArmor;

    return "Armor upgraded by " + std::to_string(increased) + ". Current armor: " + std::to_string(unit->getArmorValue()) + ".";
}

std::unique_ptr<NeutralObject> ArmorUpgradeObject::clone() const {
    return std::make_unique<ArmorUpgradeObject>(*this);
}

std::string ArmorUpgradeObject::getSymbol() const {
    return "\\";
}


std::string WeaponUpgradeObject::apply(Unit* unit) {
    if (unit == nullptr)
        return"";

    int oldAttack = unit->getAttackValue();

    unit->increaseAttack(5);

    int increased = unit->getAttackValue() - oldAttack;

    return "Weapon upgraded by " + std::to_string(increased) + ". Current attack: " + std::to_string(unit->getAttackValue()) + ".";
}

std::unique_ptr<NeutralObject> WeaponUpgradeObject::clone() const {
    return std::make_unique<WeaponUpgradeObject>(*this);
}

std::string WeaponUpgradeObject::getSymbol() const {
    return "/";
}

std::string HealingObject::getName() const {
    return "Healing potion";
}

std::string TrapObject::getName() const {
    return "Trap";
}

std::string ArmorUpgradeObject::getName() const {
    return "Armor upgrade";
}

std::string WeaponUpgradeObject::getName() const {
    return "Weapon upgrade";
}

void NeutralObject::print(std::ostream& os) const {
    os << getName();
}

std::ostream& operator<<(std::ostream& os, const NeutralObject& object) {
    object.print(os);
    return os;
}

