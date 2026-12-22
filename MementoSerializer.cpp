#include <stdexcept>
#include <vector>

#include "MementoSerializer.h"
#include "JsonParser.h"

JsonValue textList(const std::vector<std::string>& values) {
    JsonValue array = JsonValue::array();
    for (const std::string& value : values) array.push(value);
    return array;
}

std::vector<std::string> readTextList(const JsonValue& json) {
    std::vector<std::string> values;
    for (const JsonValue& item : json.items()) values.push_back(item.asString());
    return values;
}

JsonValue grid(const std::vector<std::vector<int>>& rows) {
    JsonValue array = JsonValue::array();
    for (const auto& row : rows) {
        JsonValue line = JsonValue::array();
        for (int cell : row) line.push(cell);
        array.push(line);
    }
    return array;
}

std::vector<std::vector<int>> readGrid(const JsonValue& json) {
    std::vector<std::vector<int>> rows;
    for (const JsonValue& line : json.items()) {
        rows.emplace_back();
        for (const JsonValue& cell : line.items()) rows.back().push_back(cell.asInt());
    }
    return rows;
}

std::string MementoSerializer::serialize(const GameMemento& memento) {
    JsonValue units = JsonValue::array();
    for (const UnitData& unit : memento.getUnitsData()) units.push(toJson(unit));
    JsonValue bases = JsonValue::array();
    for (const BaseData& base : memento.getBaseData()) bases.push(toJson(base));
    JsonValue objects = JsonValue::array();
    for (const NeutralObjectData& object : memento.getNeutralObjectsData()) objects.push(toJson(object));

    JsonValue root;
    root.set("units", units);
    root.set("bases", bases);
    root.set("map", toJson(memento.getMapData()));
    root.set("neutralObjects", objects);
    root.set("progress", toJson(memento.getGameProgressData()));
    return root.dump();
}

GameMemento MementoSerializer::deserialize(const std::string& body, int version) {
    if (version != GameMemento::CURRENT_VERSION) throw std::runtime_error("Unsupported save version");
    JsonValue root = JsonParser::parse(body);

    std::vector<UnitData> units;
    for (const JsonValue& item : root.at("units").items()) units.push_back(readUnit(item));
    std::vector<BaseData> bases;
    for (const JsonValue& item : root.at("bases").items()) bases.push_back(readBase(item));
    std::vector<NeutralObjectData> objects;
    for (const JsonValue& item : root.at("neutralObjects").items()) objects.push_back(readObject(item));

    return GameMemento(units, bases, readMap(root.at("map")), objects, readProgress(root.at("progress")), version);
}

JsonValue MementoSerializer::toJson(const UnitData& unit) {
    JsonValue json;
    json.set("id", unit.id);
    json.set("type", unit.type);
    json.set("health", unit.health);
    json.set("maxHealth", unit.maxHealth);
    json.set("attack", unit.attack);
    json.set("armor", unit.armor);
    json.set("x", unit.x);
    json.set("y", unit.y);
    json.set("currentOrder", unit.currentOrder);
    json.set("actionPoints", unit.actionPoints);
    json.set("cursed", unit.cursed);
    json.set("bleeding", unit.bleeding);
    json.set("inSwamp", unit.inSwamp);
    return json;
}

UnitData MementoSerializer::readUnit(const JsonValue& json) {
    UnitData unit;
    unit.id = json.at("id").asInt();
    unit.type = json.at("type").asString();
    unit.health = json.at("health").asInt();
    unit.maxHealth = json.at("maxHealth").asInt();
    unit.attack = json.at("attack").asInt();
    unit.armor = json.at("armor").asInt();
    unit.x = json.at("x").asInt();
    unit.y = json.at("y").asInt();
    unit.currentOrder = json.at("currentOrder").asString();
    unit.actionPoints = json.at("actionPoints").asInt();
    unit.cursed = json.at("cursed").asBool();
    unit.bleeding = json.at("bleeding").asBool();
    unit.inSwamp = json.at("inSwamp").asBool();
    return unit;
}

JsonValue MementoSerializer::toJson(const BuildingData& building) {
    JsonValue json;
    json.set("type", building.type);
    json.set("health", building.health);
    json.set("x", building.x);
    json.set("y", building.y);
    json.set("order", building.order);
    json.set("ownerBaseId", building.ownerBaseId);
    json.set("ownerUnitId", building.ownerUnitId);
    json.set("bonusApplied", building.bonusApplied);
    return json;
}

BuildingData MementoSerializer::readBuilding(const JsonValue& json) {
    BuildingData building;
    building.type = json.at("type").asString();
    building.health = json.at("health").asInt();
    building.x = json.at("x").asInt();
    building.y = json.at("y").asInt();
    building.order = json.at("order").asInt();
    building.ownerBaseId = json.at("ownerBaseId").asInt();
    building.ownerUnitId = json.at("ownerUnitId").asInt();
    building.bonusApplied = json.at("bonusApplied").asBool();
    return building;
}

JsonValue MementoSerializer::toJson(const BaseData& base) {
    JsonValue buildings = JsonValue::array();
    for (const BuildingData& building : base.buildings) buildings.push(toJson(building));

    JsonValue json;
    json.set("id", base.id);
    json.set("name", base.name);
    json.set("color", base.color);
    json.set("x", base.x);
    json.set("y", base.y);
    json.set("player", base.player);
    json.set("destroyed", base.destroyed);
    json.set("unitId", base.unitId);
    json.set("maxUnits", base.maxUnits);
    json.set("currentUnits", base.currentUnits);
    json.set("healsUsed", base.healsUsed);
    json.set("healedThisVisit", base.healedThisVisit);
    json.set("powerSurgeTurns", base.powerSurgeTurns);
    json.set("swamp", base.swampResources);
    json.set("plains", base.plainsResources);
    json.set("researched", textList(base.researched));
    json.set("buildings", buildings);
    return json;
}

BaseData MementoSerializer::readBase(const JsonValue& json) {
    BaseData base;
    base.id = json.at("id").asInt();
    base.name = json.at("name").asString();
    base.color = json.at("color").asInt();
    base.x = json.at("x").asInt();
    base.y = json.at("y").asInt();
    base.player = json.at("player").asBool();
    base.destroyed = json.at("destroyed").asBool();
    base.unitId = json.at("unitId").asInt();
    base.maxUnits = json.at("maxUnits").asInt();
    base.currentUnits = json.at("currentUnits").asInt();
    base.healsUsed = json.at("healsUsed").asInt();
    base.healedThisVisit = json.at("healedThisVisit").asBool();
    base.powerSurgeTurns = json.at("powerSurgeTurns").asInt();
    base.swampResources = json.at("swamp").asInt();
    base.plainsResources = json.at("plains").asInt();
    base.researched = readTextList(json.at("researched"));
    for (const JsonValue& item : json.at("buildings").items()) base.buildings.push_back(readBuilding(item));
    return base;
}

JsonValue MementoSerializer::toJson(const MapData& map) {
    JsonValue json;
    json.set("width", map.width);
    json.set("height", map.height);
    json.set("maxUnits", map.maxUnits);
    json.set("terrain", grid(map.terrainTypes));
    json.set("passable", grid(map.passable));
    return json;
}

MapData MementoSerializer::readMap(const JsonValue& json) {
    MapData map;
    map.width = json.at("width").asInt();
    map.height = json.at("height").asInt();
    map.maxUnits = json.at("maxUnits").asInt();
    map.terrainTypes = readGrid(json.at("terrain"));
    map.passable = readGrid(json.at("passable"));
    return map;
}

JsonValue MementoSerializer::toJson(const NeutralObjectData& object) {
    JsonValue json;
    json.set("type", object.type);
    json.set("x", object.x);
    json.set("y", object.y);
    json.set("charges", object.charges);
    return json;
}

NeutralObjectData MementoSerializer::readObject(const JsonValue& json) {
    NeutralObjectData object;
    object.type = json.at("type").asString();
    object.x = json.at("x").asInt();
    object.y = json.at("y").asInt();
    object.charges = json.at("charges").asInt();
    return object;
}

JsonValue MementoSerializer::toJson(const GameProgressData& progress) {
    JsonValue json;
    json.set("turnNumber", progress.turnNumber);
    json.set("playerUnitId", progress.playerUnitId);
    json.set("nextUnitId", progress.nextUnitId);
    json.set("activeMissions", textList(progress.activeMissions));
    return json;
}

GameProgressData MementoSerializer::readProgress(const JsonValue& json) {
    GameProgressData progress;
    progress.turnNumber = json.at("turnNumber").asInt();
    progress.playerUnitId = json.at("playerUnitId").asInt();
    progress.nextUnitId = json.at("nextUnitId").asInt();
    progress.activeMissions = readTextList(json.at("activeMissions"));
    return progress;
}
