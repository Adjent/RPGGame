#pragma once
#include <string>

#include "GameMemento.h"
#include "JsonValue.h"

class MementoSerializer {
public:
    static std::string serialize(const GameMemento& memento);
    static GameMemento deserialize(const std::string& body, int version);

private:
    static JsonValue toJson(const UnitData& unit);
    static JsonValue toJson(const BuildingData& building);
    static JsonValue toJson(const BaseData& base);
    static JsonValue toJson(const MapData& map);
    static JsonValue toJson(const NeutralObjectData& object);
    static JsonValue toJson(const GameProgressData& progress);

    static UnitData readUnit(const JsonValue& json);
    static BuildingData readBuilding(const JsonValue& json);
    static BaseData readBase(const JsonValue& json);
    static MapData readMap(const JsonValue& json);
    static NeutralObjectData readObject(const JsonValue& json);
    static GameProgressData readProgress(const JsonValue& json);
};
