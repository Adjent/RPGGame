#include "UnitOrder.h"

const char* unitOrderToString(UnitOrder order) {
    switch (order) {
    case UnitOrder::None: return "none";
    case UnitOrder::Aggressive: return "aggressive";
    case UnitOrder::Defensive: return "defensive";
    case UnitOrder::PowerSurge: return "power_surge";
    }
    return "none";
}

bool parseUnitOrder(const std::string& text, UnitOrder& order) {
    for (UnitOrder candidate : { UnitOrder::None, UnitOrder::Aggressive, UnitOrder::Defensive, UnitOrder::PowerSurge }) {
        if (text == unitOrderToString(candidate)) {
            order = candidate;
            return true;
        }
    }
    return false;
}
