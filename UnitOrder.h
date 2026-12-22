#pragma once
#include <string>

enum class UnitOrder {
    None,
    Aggressive,
    Defensive,
    PowerSurge
};

const char* unitOrderToString(UnitOrder order);
bool parseUnitOrder(const std::string& text, UnitOrder& order);
