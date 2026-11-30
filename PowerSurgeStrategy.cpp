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
    int ux = field->getX(unit);
    int uy = field->getY(unit);

    int px = field->getX(player);
    int py = field->getY(player);

    int distance =
        abs(ux - px) +
        abs(uy - py);

    if (distance <= unit->getRange()) {
        if (rand() % 100 < 50) {
            unit->attackTarget(player, field);

            return {
                ActionType::Attack,
                "",
                true
            };
        }

        return {
            ActionType::Wait,
            "",
            false
        };
    }

    return moveTowards(unit, field, px, py);
}