#include "DefensiveStrategy.h"
#include "StrategyUtils.h"

ActionResult DefensiveStrategy::execute(
    Unit* unit,
    Unit* player,
    GameField* field,
    int baseX,
    int baseY
) {
    return moveTowards(unit, field, baseX, baseY);
}