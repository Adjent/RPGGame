#pragma once
#include "UnitOrder.h"

class Unit;
class Base;

class StrategySelector {
public:
    static UnitOrder select(const Unit& unit, const Base& base);
};
