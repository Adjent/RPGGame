#pragma once

#include "ActionResult.h"

class Unit;
class GameField;

class MovementStrategy {
public:
    virtual ~MovementStrategy() = default;
    virtual ActionResult execute(
        Unit* unit,
        Unit* player,
        GameField* field,
        int baseX,
        int baseY
    ) = 0;
};