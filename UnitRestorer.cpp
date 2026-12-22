#include <stdexcept>

#include "UnitRestorer.h"
#include "HammerTankUnit.h"
#include "MaceTankUnit.h"
#include "SwordMeleeUnit.h"
#include "AxeMeleeUnit.h"
#include "ArcherRangedUnit.h"
#include "MageRangedUnit.h"

std::unique_ptr<Unit> UnitRestorer::create(const std::string& type, int id) {
    std::unique_ptr<Unit> candidates[] = {
        std::make_unique<Hammer>(id), std::make_unique<Mace>(id), std::make_unique<Sword>(id),
        std::make_unique<Axe>(id), std::make_unique<Archer>(id), std::make_unique<Mage>(id)
    };
    for (auto& candidate : candidates) {
        if (candidate->getType() == type) return std::move(candidate);
    }
    throw std::runtime_error("Invalid save data: unknown unit type");
}

std::unique_ptr<Unit> UnitRestorer::restore(const UnitData& data) {
    std::unique_ptr<Unit> unit = create(data.type, data.id);
    int maxDifference = data.maxHealth - unit->getMaxHealthValue();
    if (maxDifference > 0) unit->increaseMaxHealth(maxDifference);
    else unit->decreaseMaxHealth(-maxDifference);
    int lostHealth = unit->getHealthValue() - data.health;
    if (lostHealth > 0) unit->takeDamage(lostHealth, false, true);

    int armorDifference = data.armor - unit->getBaseArmorValue();
    if (armorDifference > 0) unit->increaseArmor(armorDifference);
    else unit->reduceArmor(-armorDifference);

    int attackDifference = data.attack - unit->getAttackValue();
    if (attackDifference > 0) unit->increaseAttack(attackDifference);
    else unit->decreaseAttack(-attackDifference);

    if (data.cursed) unit->applyCurse();
    if (data.bleeding) unit->applyBleeding();
    unit->setInSwamp(data.inSwamp);
    unit->setActionPoints(data.actionPoints);
    UnitOrder order = UnitOrder::None;
    if (!parseUnitOrder(data.currentOrder, order)) throw std::runtime_error("Invalid save data: unknown unit order");
    unit->setCurrentOrder(order);
    return unit;
}
