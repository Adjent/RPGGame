#include <map>
#include <set>
#include <stdexcept>
#include <utility>

#include "DataValidator.h"
#include "Base.h"
#include "Building.h"

namespace {
    const int MAX_SIDE = 200;
    const int MAX_STAT = 100000;
    const int MAX_RESOURCE = 1000000000;

    void require(bool condition, const char* what) {
        if (!condition) throw std::runtime_error(std::string("Invalid save data: ") + what);
    }

    bool inRange(int value, int low, int high) { return value >= low && value <= high; }

    bool isBuildingName(const std::string& name) {
        return name == buildingTypeToString(BuildingType::Hospital) || name == buildingTypeToString(BuildingType::Weaponsmith) || name == buildingTypeToString(BuildingType::Armorsmith);
    }
}

void DataValidator::validate(const UnitData& unit) {
    require(unit.id > 0, "unit id");
    require(inRange(unit.maxHealth, 0, MAX_STAT) && inRange(unit.health, 0, unit.maxHealth), "unit health");
    require(inRange(unit.armor, 0, MAX_STAT) && inRange(unit.attack, 0, MAX_STAT), "unit stats");
    require(inRange(unit.actionPoints, 0, Base::POWER_SURGE_ACTIONS), "action points");
    require(unit.x >= 0 && unit.y >= 0, "unit position");
}

void DataValidator::validate(const BuildingData& building) {
    require(isBuildingName(building.type), "unknown building type");
    require(inRange(building.health, 1, MAX_STAT), "building health");
    require(building.ownerBaseId > 0 && building.ownerUnitId >= 0, "building owner id");
    require(building.x >= 0 && building.y >= 0 && building.order >= 0, "building position");
}

void DataValidator::validate(const BaseData& base) {
    require(base.id > 0 && !base.name.empty(), "base id or name");
    require(inRange(base.color, static_cast<int>(BaseColor::Red), static_cast<int>(BaseColor::Gray)), "base color");
    require(base.x >= 0 && base.y >= 0, "base position");
    require(base.maxUnits >= 1 && inRange(base.currentUnits, 0, base.maxUnits), "base unit count");
    require(base.unitId >= 0 && base.currentUnits == (base.unitId != 0 ? 1 : 0), "base unit reference");
    require(!base.destroyed || (base.unitId == 0 && base.buildings.empty()), "destroyed base");
    require(inRange(base.healsUsed, 0, Base::MAX_HEALS), "heal counter");
    require(inRange(base.powerSurgeTurns, 0, Base::POWER_SURGE_TURNS), "power surge counter");
    require(inRange(base.swampResources, 0, MAX_RESOURCE) && inRange(base.plainsResources, 0, MAX_RESOURCE), "resources");

    std::set<std::string> researched;
    for (const std::string& name : base.researched) {
        require(isBuildingName(name) && researched.insert(name).second, "research list");
    }
    require(base.player || (base.researched.empty() && base.swampResources == 0 && base.plainsResources == 0),
        "only the player base has resources and research");

    for (const BuildingData& building : base.buildings) {
        validate(building);
        require(building.ownerBaseId == base.id && building.ownerUnitId == base.unitId, "building owner does not match its base");
    }
}

void DataValidator::validate(const MapData& map) {
    require(inRange(map.width, 1, MAX_SIDE) && inRange(map.height, 1, MAX_SIDE), "map size");
    require(inRange(map.maxUnits, 0, MAX_SIDE * MAX_SIDE), "unit limit");
    require(map.terrainTypes.size() == static_cast<std::size_t>(map.height)
        && map.passable.size() == map.terrainTypes.size(), "map rows");
    for (std::size_t y = 0; y < map.terrainTypes.size(); ++y) {
        require(map.terrainTypes[y].size() == static_cast<std::size_t>(map.width)
            && map.passable[y].size() == map.terrainTypes[y].size(), "map row length");
    }
}

void DataValidator::validate(const NeutralObjectData& object) {
    require(!object.type.empty(), "neutral object type");
    require(object.x >= 0 && object.y >= 0, "neutral object position");
    require(object.charges == -1 || object.charges >= 1, "neutral object charges");
}

void DataValidator::validate(const GameProgressData& progress) {
    require(progress.turnNumber >= 1, "turn number");
    require(progress.playerUnitId >= 0 && progress.nextUnitId >= 1, "unit counters");
}

void DataValidator::validate(const GameMemento& memento) {
    require(memento.getVersion() == GameMemento::CURRENT_VERSION, "unsupported version");

    const MapData& map = memento.getMapData();
    const GameProgressData& progress = memento.getGameProgressData();
    validate(map);
    validate(progress);

    auto onMap = [&map](int x, int y) { return x < map.width && y < map.height; };

    std::set<int> unitIds;
    std::set<std::pair<int, int>> unitCells;
    for (const UnitData& unit : memento.getUnitsData()) {
        validate(unit);
        require(unit.id < progress.nextUnitId && unitIds.insert(unit.id).second, "unit id");
        require(onMap(unit.x, unit.y) && unitCells.insert({ unit.x, unit.y }).second, "unit position");
    }
    require(unitIds.size() <= static_cast<std::size_t>(map.maxUnits), "unit limit");
    require(progress.playerUnitId == 0 || unitIds.count(progress.playerUnitId) != 0, "player unit reference");

    std::set<int> baseIds;
    std::set<int> ownedUnits;
    std::set<int> buildingOrders;
    int playerBases = 0;
    for (const BaseData& base : memento.getBaseData()) {
        validate(base);
        require(baseIds.insert(base.id).second, "repeated base id");
        require(onMap(base.x, base.y), "base position");
        if (base.unitId != 0) {
            require(unitIds.count(base.unitId) != 0 && ownedUnits.insert(base.unitId).second, "base unit reference");
        }
        if (base.player) {
            require(++playerBases == 1, "more than one player base");
            require(base.destroyed || (base.unitId != 0 && progress.playerUnitId == base.unitId), "player unit of the player base");
        }
        for (const BuildingData& building : base.buildings) {
            require(onMap(building.x, building.y), "building position");
            require(buildingOrders.insert(building.order).second, "repeated building order");
        }
    }

    for (const NeutralObjectData& object : memento.getNeutralObjectsData()) {
        validate(object);
        require(onMap(object.x, object.y), "neutral object position");
    }

    require(progress.activeMissions == missionsFor(memento.getBaseData()), "missions do not match the bases");
}

std::vector<std::string> DataValidator::missionsFor(const std::vector<BaseData>& bases) {
    std::vector<std::string> missions;
    for (const BaseData& base : bases) {
        if (!base.player && !base.destroyed) missions.push_back("Destroy " + base.name);
    }
    return missions;
}
