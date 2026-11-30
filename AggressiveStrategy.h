#pragma once

#include "MovementStrategy.h"

class AggressiveStrategy : public MovementStrategy {
public:
    ActionResult execute(
        Unit* unit,
        Unit* player,
        GameField* field,
        int baseX,
        int baseY
    ) override;
};