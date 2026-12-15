#include "PowerSurgeStrategy.h"
#include "StrategyUtils.h"
#include "Unit.h"
#include "GameField.h"

ActionResult PowerSurgeStrategy::execute(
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
        if (rand() % 100 < 20 && field->getMediator().attackBuilding(*field, unit, buildingInRange)) {
            return { ActionType::AttackBuilding, "", true, "", buildingInRange };
        }
    }

    if (distance <= unit->getRange()) {
        if (rand() % 100 < 50) {
            field->getMediator().attackUnit(*field, unit, player);
            return { ActionType::Attack,"",true };
        }
        return { ActionType::Wait,"",false };
    }
    return moveTowards(unit, field, px, py);
}