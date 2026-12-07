#pragma once

#include <memory>
#include "Building.h"

class Base;
class Unit;

class BuildingFactory {
public:
    static std::unique_ptr<Building> create(
        BuildingType type,
        Base* base,
        Unit* unit
    );
};
