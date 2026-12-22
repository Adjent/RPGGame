#include <algorithm>
#include <map>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include "GameEngine.h"
#include "GameField.h"
#include "UnitRestorer.h"
#include "UnitFactory.h"
#include "BuildingFactory.h"
#include "Hospital.h"
#include "Weaponsmith.h"
#include "Armorsmith.h"
#include "Plains.h"
#include "Swamp.h"
#include "Mountains.h"
#include "TerrainProxy.h"

namespace {
    const int MAX_SIDE = 200;
    const int MAX_STAT = 100000;
    struct PendingBuilding {
        const BuildingData* data;
        Base* base;
        Unit* owner;
    };

    const BuildingType BUILDING_TYPES[] = { BuildingType::Hospital, BuildingType::Weaponsmith, BuildingType::Armorsmith };

    void check(bool condition, const char* what) {
        if (!condition) throw std::runtime_error(std::string("Invalid save data: ") + what);
    }

    bool inRange(int value, int limit = MAX_STAT) { return value >= 0 && value <= limit; }

    BuildingType parseBuilding(const std::string& name) {
        for (BuildingType type : BUILDING_TYPES) {
            if (name == buildingTypeToString(type)) return type;
        }
        throw std::runtime_error("Invalid save data: unknown building type");
    }

    std::unique_ptr<Building> makeBuilding(BuildingType type, Base* base, Unit* unit) {
        switch (type) {
        case BuildingType::Hospital: return std::make_unique<Hospital>(base, unit, false);
        case BuildingType::Weaponsmith: return std::make_unique<Weaponsmith>(base, unit, false);
        case BuildingType::Armorsmith: return std::make_unique<Armorsmith>(base, unit, false);
        }
        throw std::runtime_error("Invalid save data: unknown building type");
    }

    std::unique_ptr<Terrain> makeTerrain(int type, bool passable) {
        std::unique_ptr<Terrain> real;
        switch (static_cast<TerrainType>(type)) {
        case TerrainType::Plains: real = std::make_unique<Plains>(); break;
        case TerrainType::Swamp: real = std::make_unique<Swamp>(); break;
        case TerrainType::Mountains: real = std::make_unique<Mountains>(); break;
        default: throw std::runtime_error("Invalid save data: unknown terrain type");
        }
        return std::make_unique<TerrainProxy>(std::move(real), passable);
    }

    std::unique_ptr<NeutralObject> makeObject(const std::string& name) {
        std::unique_ptr<NeutralObject> candidates[] = {
            std::make_unique<HealingObject>(), std::make_unique<TrapObject>(),
            std::make_unique<ArmorUpgradeObject>(), std::make_unique<WeaponUpgradeObject>()
        };
        for (auto& candidate : candidates) {
            if (candidate->getName() == name) return std::move(candidate);
        }
        throw std::runtime_error("Invalid save data: unknown neutral object");
    }

    int chargesOf(const NeutralObject& object) { return object.disappearsAfterUse() ? 1 : -1; }

    std::vector<std::string> missionsFor(const std::vector<BaseData>& bases) {
        std::vector<std::string> missions;
        for (const BaseData& base : bases) {
            if (!base.player && !base.destroyed) missions.push_back("Destroy " + base.name);
        }
        return missions;
    }

    void restoreResearch(PlayerBase& base, BuildingType type) {
        BuildingCost cost = PlayerBase::getResearchCost(type);
        base.addSwampResource(cost.swamp);
        base.addPlainsResource(cost.plains);
        check(base.researchBuilding(type), "repeated research entry");
    }
}

GameEngine::GameEngine(GameField& field) : field(field) {}

GameMemento GameEngine::createMemento() const {
    MapData map;
    map.width = field.getWidth();
    map.height = field.getHeight();
    map.maxUnits = field.getmaxUnits();

    std::vector<NeutralObjectData> objects;
    for (int y = 0; y < map.height; ++y) {
        map.terrainTypes.emplace_back();
        map.passable.emplace_back();
        for (int x = 0; x < map.width; ++x) {
            const Terrain* terrain = field.getTerrainAt(x, y);
            map.terrainTypes.back().push_back(terrain ? static_cast<int>(terrain->getType()) : -1);
            map.passable.back().push_back(terrain && terrain->canEnter() ? 1 : 0);

            if (const NeutralObject* object = field.getNeutralObjectAt(x, y)) {
                objects.push_back({ object->getName(), x, y, chargesOf(*object) });
            }
        }
    }

    std::vector<UnitData> units;
    for (Unit* unit : field) {
        UnitData data;
        data.id = unit->getId();
        data.type = unit->getType();
        data.health = unit->getHealthValue();
        data.maxHealth = unit->getMaxHealthValue();
        data.attack = unit->getAttackValue();
        data.armor = unit->getBaseArmorValue();
        data.x = field.getX(unit);
        data.y = field.getY(unit);
        data.currentOrder = unitOrderToString(unit->getCurrentOrder());
        data.actionPoints = unit->getActionPoints();
        data.cursed = unit->getCursedStatus();
        data.bleeding = unit->getBleedingStatus();
        data.inSwamp = unit->getSwampStatus();
        units.push_back(data);
    }

    std::vector<BaseData> bases;
    for (const auto& base : field.getBases()) {
        BaseData data;
        data.name = base->getName();
        data.color = static_cast<int>(base->getColor());
        data.x = field.getX(base.get());
        data.y = field.getY(base.get());
        data.player = base->isPlayerControlled();
        data.destroyed = base->isDestroyed();
        data.unitId = base->getUnit() ? base->getUnit()->getId() : 0;
        data.maxUnits = base->getMaxUnits();
        data.currentUnits = base->getCurrentUnitsCount();
        data.healsUsed = base->getHealsUsed();
        data.healedThisVisit = base->wasHealedThisVisit();
        data.powerSurgeTurns = base->getPowerSurgeTurns();

        if (data.player) {
            const PlayerBase& player = static_cast<const PlayerBase&>(*base);
            data.swampResources = player.getSwampResources();
            data.plainsResources = player.getPlainsResources();
            for (BuildingType type : BUILDING_TYPES) {
                if (player.isBuildingResearched(type)) data.researched.push_back(buildingTypeToString(type));
            }
        }
        int order = 0;
        for (const auto& building : field.getBuildings()) {
            if (building->isDestroyed()) continue;
            if (building->getOwnerBase() == base.get()) {
                data.buildings.push_back({ buildingTypeToString(building->getType()), building->getHealth(),
                    field.getX(building.get()), field.getY(building.get()), order, building->isBonusApplied() });
            }
            ++order;
        }
        bases.push_back(data);
    }

    GameProgressData progress;
    progress.turnNumber = turnNumber;
    for (Unit* unit : field) {
        if (unit == field.getPlayerUnit()) progress.playerUnitId = unit->getId();
    }
    progress.nextUnitId = UnitFactory::peekNextId();
    progress.activeMissions = missionsFor(bases);

    return GameMemento(units, bases, map, objects, progress);
}

void GameEngine::restore(const GameMemento& memento) {
    check(memento.getVersion() == GameMemento::CURRENT_VERSION, "unsupported version");

    const MapData& map = memento.getMapData();
    const GameProgressData& progress = memento.getGameProgressData();
    check(map.width > 0 && map.width <= MAX_SIDE && map.height > 0 && map.height <= MAX_SIDE, "map size");
    check(inRange(map.maxUnits, MAX_SIDE * MAX_SIDE), "unit limit");
    check(map.terrainTypes.size() == static_cast<std::size_t>(map.height) && map.passable.size() == map.terrainTypes.size(), "map rows");
    check(progress.turnNumber >= 1, "turn number");
    check(progress.activeMissions == missionsFor(memento.getBaseData()), "missions do not match the bases");

    std::vector<std::unique_ptr<Unit>> pending;
    std::map<int, Unit*> unitsById;
    GameField loaded(map.width, map.height, map.maxUnits);

    for (int y = 0; y < map.height; ++y) {
        check(map.terrainTypes[y].size() == static_cast<std::size_t>(map.width) && map.passable[y].size() == map.terrainTypes[y].size(), "map row length");
        for (int x = 0; x < map.width; ++x) {
            if (map.terrainTypes[y][x] >= 0) loaded.setTerrain(x, y, makeTerrain(map.terrainTypes[y][x], map.passable[y][x] != 0));
        }
    }

    for (const UnitData& data : memento.getUnitsData()) {
        check(data.id > 0 && data.id < progress.nextUnitId && !unitsById.count(data.id), "unit id");
        check(inRange(data.maxHealth) && inRange(data.health, data.maxHealth) && inRange(data.armor) && inRange(data.attack), "unit stats");
        check(inRange(data.actionPoints, Base::POWER_SURGE_ACTIONS), "action points");
        pending.push_back(UnitRestorer::restore(data));
        unitsById[data.id] = pending.back().get();
    }

    int playerBases = 0;
    std::vector<std::pair<Base*, Unit*>> links;
    std::vector<PendingBuilding> buildings;
    for (const BaseData& data : memento.getBaseData()) {
        check(inRange(data.color, static_cast<int>(BaseColor::Gray)), "base color");
        check(inRange(data.healsUsed, Base::MAX_HEALS) && inRange(data.powerSurgeTurns, Base::POWER_SURGE_TURNS), "base counters");
        check(inRange(data.swampResources, 1000000000) && inRange(data.plainsResources, 1000000000), "resources");

        std::unique_ptr<Base> base;
        BaseColor color = static_cast<BaseColor>(data.color);
        if (data.player) {
            check(++playerBases == 1, "more than one player base");
            auto player = std::make_unique<PlayerBase>(data.name, color);
            for (const std::string& name : data.researched) restoreResearch(*player, parseBuilding(name));
            player->addSwampResource(data.swampResources);
            player->addPlainsResource(data.plainsResources);
            base = std::move(player);
        }
        else {
            base = std::make_unique<Base>(data.name, color);
        }

        Base* basePtr = base.get();
        check(data.maxUnits == basePtr->getMaxUnits(), "base unit limit");
        Unit* owner = nullptr;
        if (data.unitId != 0) {
            check(!data.destroyed && unitsById.count(data.unitId), "base unit reference");
            owner = unitsById[data.unitId];
            for (const auto& link : links) check(link.second != owner, "unit shared by two bases");
        }
        check(data.currentUnits == (owner ? 1 : 0), "base unit count");
        check(!data.player || data.destroyed || (owner && progress.playerUnitId == data.unitId), "player unit of the player base");
        check(loaded.addBase(std::move(base), data.x, data.y), "base position");
        links.push_back({ basePtr, owner });

        for (const BuildingData& building : data.buildings) {
            check(!data.destroyed && building.health > 0 && inRange(building.health), "building state");
            buildings.push_back({ &building, basePtr, owner });
        }
    }
    std::sort(buildings.begin(), buildings.end(), [](const PendingBuilding& left, const PendingBuilding& right) {
        return left.data->order < right.data->order;
        });
    for (const PendingBuilding& item : buildings) {
        auto restored = makeBuilding(parseBuilding(item.data->type), item.base, item.owner);
        restored->restoreState(item.data->health, item.data->bonusApplied);
        check(loaded.addBuilding(std::move(restored), item.data->x, item.data->y), "building position");
    }

    const std::vector<UnitData>& unitData = memento.getUnitsData();
    for (std::size_t i = 0; i < pending.size(); ++i) {
        const int x = unitData[i].x;
        const int y = unitData[i].y;
        check(x >= 0 && x < map.width && y >= 0 && y < map.height && !loaded.getUnitAt(x, y) && loaded.getUnitsCount() < loaded.getmaxUnits(), "unit position or unit limit");
        check(loaded.addUnit(std::move(pending[i]), x, y), "unit position");
    }

    for (std::size_t i = 0; i < links.size(); ++i) {
        const BaseData& data = memento.getBaseData()[i];
        if (links[i].second) links[i].first->setUnit(links[i].second, false);
        links[i].first->restoreState(data.destroyed, data.healsUsed, data.healedThisVisit, data.powerSurgeTurns);
    }

    for (const NeutralObjectData& data : memento.getNeutralObjectsData()) {
        auto object = makeObject(data.type);
        check(data.charges == chargesOf(*object), "neutral object charges");
        check(loaded.placeNeutralObject(std::move(object), data.x, data.y), "neutral object position");
    }

    if (progress.playerUnitId != 0) {
        check(unitsById.count(progress.playerUnitId) != 0, "player unit reference");
        loaded.setPlayerUnit(unitsById[progress.playerUnitId]);
    }

    field = std::move(loaded);
    turnNumber = progress.turnNumber;
    UnitFactory::setNextId(progress.nextUnitId);
}
