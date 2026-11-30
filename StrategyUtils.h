#pragma once

#include "ActionResult.h"

class Unit;
class GameField;

ActionResult moveRandomly(Unit* unit, GameField* field);

ActionResult moveTowards(
    Unit* unit,
    GameField* field,
    int targetX,
    int targetY
);