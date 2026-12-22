#include "StrategySelector.h"
#include "Unit.h"
#include "Base.h"

UnitOrder StrategySelector::select(const Unit& unit, const Base& base) {
    if (base.isPowerSurgeActive()) return UnitOrder::PowerSurge;
    if (unit.getHealthValue() * 2 < unit.getMaxHealthValue() && base.hasHealsLeft()) return UnitOrder::Defensive;
    return UnitOrder::Aggressive;
}
