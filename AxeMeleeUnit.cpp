#include "AxeMeleeUnit.h"
#include <iostream>

Axe::Axe(int id) : Melee(id, 1) {} 

void Axe::onHit(Unit* target, bool ignoredArmor) {
    if (target && !target->isDead() && !target->getBleedingStatus()) {
        std::cout << "Bleeding! " << target->getType() << "'s armor decrease by 3.\n";
        target->reduceArmor(5);
        target->applyBleeding();
    }
}

std::string Axe::getType() const {
    return "Viking";
}

char Axe::getSymbol() const {
    return 'V';
}

std::unique_ptr<Unit> Axe::clone() const {
    return std::make_unique<Axe>(*this);
}