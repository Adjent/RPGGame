#pragma once
#include <string>
#include <vector>

#include "GameMemento.h"

class DataValidator {
public:
    static void validate(const UnitData& unit);
    static void validate(const BuildingData& building);
    static void validate(const BaseData& base);
    static void validate(const MapData& map);
    static void validate(const NeutralObjectData& object);
    static void validate(const GameProgressData& progress);
    static void validate(const GameMemento& memento);
    static std::vector<std::string> missionsFor(const std::vector<BaseData>& bases);
};
