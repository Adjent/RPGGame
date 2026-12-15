#include "MageRangedUnit.h"
#include <iostream>

Mage::Mage(int id) : Ranged(id, 3) {}


void Mage::onHit(Unit* target, bool ignoredArmor) {
    if (target && !target->isDead()) {
        std::cout << this->getType() << " #" << this->getId() << " cursed " << target->getType() << " #" << target->getId() << "!\n";
        target->applyCurse();
    }
}

std::string Mage::getType() const {
    return "Wizrd";
}

char Mage::getSymbol()const {
    return 'W';
}

std::unique_ptr<Unit> Mage::clone() const {
    return std::make_unique<Mage>(*this);
}
