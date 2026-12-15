#include "HammerTankUnit.h"
#include <iostream>
#include <cstdlib> 

Hammer::Hammer(int id) : Tank(id, 1) {}

void Hammer::onHit(Unit* target, bool ignoredArmor) {
    if (target && !target->isDead()) {
        if (rand() % 100 < 25) {
            std::cout << target->getType() << " stunned! Double damage!\n";
            target->takeDamage(getAttackValue(), true, ignoredArmor);
        }
    }
}

std::string Hammer::getType() const {
    return "Hammerman";
}

char Hammer::getSymbol()const {
    return 'H';
}

std::unique_ptr<Unit> Hammer::clone() const {
    return std::make_unique<Hammer>(*this);
}