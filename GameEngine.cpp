#include <algorithm>
#include <map>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include "Armorsmith.h"
#include "BuildingFactory.h"
#include "DataValidator.h"
#include "GameEngine.h"
#include "GameField.h"
#include "Hospital.h"
#include "Mountains.h"
#include "Plains.h"
#include "Swamp.h"
#include "TerrainProxy.h"
#include "UnitFactory.h"
#include "UnitRestorer.h"
#include "Weaponsmith.h"

namespace {
    const BuildingType BUILDING_TYPES[] = { BuildingType::Hospital, BuildingType::Weaponsmith, BuildingType::Armorsmith };

    void check(bool condition, const char* what) {
        if (!condition) throw std::runtime_error(std::string("Invalid save data: ") + what);
    }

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
        data.id = static_cast<int>(bases.size()) + 1;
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
                BuildingData saved;
                saved.ownerBaseId = data.id;
                saved.ownerUnitId = building->getOwnerUnit() ? building->getOwnerUnit()->getId() : 0;
                saved.type = buildingTypeToString(building->getType());
                saved.health = building->getHealth();
                saved.x = field.getX(building.get());
                saved.y = field.getY(building.get());
                saved.order = order;
                saved.bonusApplied = building->isBonusApplied();
                data.buildings.push_back(saved);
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
    progress.activeMissions = DataValidator::missionsFor(bases);

    return GameMemento(units, bases, map, objects, progress);
}

void GameEngine::restore(const GameMemento& memento) {
    DataValidator::validate(memento);
    const MapData& map = memento.getMapData();
    const GameProgressData& progress = memento.getGameProgressData();
    const std::vector<UnitData>& unitData = memento.getUnitsData();
    std::vector<std::unique_ptr<Unit>> pending;
    GameField loaded(map.width, map.height, map.maxUnits);

    for (int y = 0; y < map.height; ++y) {
        for (int x = 0; x < map.width; ++x) {
            if (map.terrainTypes[y][x] >= 0) loaded.setTerrain(x, y, makeTerrain(map.terrainTypes[y][x], map.passable[y][x] != 0));
        }
    }
    std::map<int, Unit*> unitsById;
    std::map<int, Base*> basesById;
    for (const UnitData& data : unitData) {
        pending.push_back(UnitRestorer::restore(data));
        unitsById[data.id] = pending.back().get();
    }
    std::vector<const BuildingData*> buildings;
    for (const BaseData& data : memento.getBaseData()) {
        std::unique_ptr<Base> base;
        const BaseColor color = static_cast<BaseColor>(data.color);
        if (data.player) base = std::make_unique<PlayerBase>(data.name, color);
        else base = std::make_unique<Base>(data.name, color);

        check(data.maxUnits == base->getMaxUnits(), "base unit limit");
        basesById[data.id] = base.get();
        check(loaded.addBase(std::move(base), data.x, data.y), "base position");

        for (const BuildingData& building : data.buildings) buildings.push_back(&building);
    }
    std::sort(buildings.begin(), buildings.end(), [](const BuildingData* left, const BuildingData* right) {
        return left->order < right->order;
        });
    for (const BuildingData* data : buildings) {
        Unit* owner = data->ownerUnitId != 0 ? unitsById.at(data->ownerUnitId) : nullptr;
        auto building = makeBuilding(parseBuilding(data->type), basesById.at(data->ownerBaseId), owner);
        building->applyData(*data);
        check(loaded.addBuilding(std::move(building), data->x, data->y), "building position");
    }
    for (std::size_t i = 0; i < pending.size(); ++i) {
        const int x = unitData[i].x;
        const int y = unitData[i].y;
        check(!loaded.getUnitAt(x, y), "unit position");
        check(loaded.addUnit(std::move(pending[i]), x, y), "unit position");
    }
    for (const BaseData& data : memento.getBaseData()) {
        Base* base = basesById.at(data.id);
        if (data.unitId != 0) base->setUnit(unitsById.at(data.unitId), false);
        base->applyData(data);
    }

    for (const NeutralObjectData& data : memento.getNeutralObjectsData()) {
        auto object = makeObject(data.type);
        check(data.charges == chargesOf(*object), "neutral object charges");
        check(loaded.placeNeutralObject(std::move(object), data.x, data.y), "neutral object position");
    }

    if (progress.playerUnitId != 0) loaded.setPlayerUnit(unitsById.at(progress.playerUnitId));

    field = std::move(loaded);
    turnNumber = progress.turnNumber;
    UnitFactory::setNextId(progress.nextUnitId);
}
