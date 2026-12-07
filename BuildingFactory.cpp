#include "BuildingFactory.h"

#include "Hospital.h"
#include "Weaponsmith.h"
#include "Armorsmith.h"

std::unique_ptr<Building> BuildingFactory::create(
    BuildingType type,
    Base* base,
    Unit* unit
) {
    switch (type) {
    case BuildingType::Hospital:
        return std::make_unique<Hospital>(base, unit);

    case BuildingType::Weaponsmith:
        return std::make_unique<Weaponsmith>(base, unit);

    case BuildingType::Armorsmith:
        return std::make_unique<Armorsmith>(base, unit);
    }

    return nullptr;
}
