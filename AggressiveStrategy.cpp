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
    int px = field->getX(player);
    int py = field->getY(player);
    int distance = field->getDistance(unit, player);

    Building* buildingInRange = field->getMediator().findBuildingInRange(*field, unit);

    if (buildingInRange != nullptr) {
        if (rand() % 100 < 30 && field->getMediator().attackBuilding(*field, unit, buildingInRange)) {
            return { ActionType::AttackBuilding, "", true, "", buildingInRange };
        }
    }

    if (distance <= unit->getRange()) {
        if (rand() % 100 < 70) {
            field->getMediator().attackUnit(*field, unit, player);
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