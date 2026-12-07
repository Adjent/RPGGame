#include "AggressiveStrategy.h"
#include "StrategyUtils.h"
#include "Unit.h"
#include "GameField.h"

ActionResult AggressiveStrategy::execute(
    Unit* unit,
    Unit* player,
    GameField* field,
    int baseX,
    int baseY
) {
    int ux = field->getX(unit);
    int uy = field->getY(unit);
    int px = field->getX(player);
    int py = field->getY(player);
    int distance = abs(ux - px) + abs(uy - py);

    for (const auto& building : field->getBuildings()) {
        if (!building->isDestroyed() && building->getOwnerBase() && building->getOwnerBase()->isPlayerControlled()) {
            int buildingDistance = abs(ux - field->getX(building.get())) + abs(uy - field->getY(building.get()));
            if (buildingDistance <= unit->getRange()) {
                if (rand() % 100 < 30 && unit->attackBuilding(building.get(), field)) {
                    return { ActionType::AttackBuilding, "", true };
                }
                break;
            }
        }
    }

    if (distance <= unit->getRange()) {
        if (rand() % 100 < 70) {
            unit->attackTarget(player, field);
            return {
                ActionType::Attack,
                "",
                true
            };
        }

        return moveRandomly(unit, field);
    }
    if (rand() % 100 < 60) {
        return moveTowards(unit, field, px, py);
    }

    return moveRandomly(unit, field);
}