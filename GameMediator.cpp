#include <cstdlib>
#include <iostream>

#include "GameMediator.h"
#include "GameField.h"
#include "PlayerBase.h"
#include "Unit.h"
#include "Terrain.h"
#include "BuildingFactory.h"
#include "Base.h"
#include "UnitFactory.h"
#include "LogUtils.h"

//logger
void GameMediator::setLogger(std::shared_ptr<ILogger> newLogger) {
    if (newLogger == nullptr) newLogger = std::make_shared<NullLogger>();
    logger = std::move(newLogger);
}

Base* GameMediator::findBaseOfUnit(GameField& field, Unit* unit) {
    for (const auto& base : field.getBases()) {
        if (base->getUnit() == unit) return base.get();
    }
    return nullptr;
}

MoveResult GameMediator::refuseMove(Unit* unit, int x, int y, const std::string& reason) {
    logger->record(LogLevel::Warning, "UNIT", toText(*unit) + " cannot move to (" + std::to_string(x) + "," + std::to_string(y) + "): " + reason);
    return {};
}

void GameMediator::logAttackEffects(Unit* attacker, Unit* target, int healthAfterHit, bool wasBleeding, bool wasCursed) {
    int extraDamage = healthAfterHit - target->getHealthValue();
    if (extraDamage > 0) {
        logger->record(LogLevel::Info, "COMBAT", "Critical hit! " + toText(*attacker) + " deals " + std::to_string(extraDamage) + " extra damage to " + toText(*target));
    }
    if (!wasBleeding && target->getBleedingStatus()) {
        logger->record(LogLevel::Info, "COMBAT", toText(*attacker) + " used its ability: " + toText(*target) + " is bleeding");
    }
    if (!wasCursed && target->getCursedStatus()) {
        logger->record(LogLevel::Info, "COMBAT", toText(*attacker) + " used its ability: " + toText(*target) + " is cursed");
    }
}

void GameMediator::logDestruction(Unit* target, Base* targetBase) {
    if (!target->isDead()) return;
    logger->record(LogLevel::Alert, "COMBAT", "Unit " + toText(*target) + " destroyed!");
    if (targetBase != nullptr && targetBase->isDestroyed()) {
        logger->record(LogLevel::Alert, "BASE", "Base " + targetBase->getName() + " destroyed!");
    }
}

//building
bool GameMediator::placeBuilding(
    GameField& field,
    BuildingType type,
    Base* base,
    Unit* unit,
    int x,
    int y
) {
    std::unique_ptr<Building> newBuilding = BuildingFactory::create(type, base, unit);
    if (!newBuilding) return false;
    if (!field.addBuilding(std::move(newBuilding), x, y)) return false;
    if (base != nullptr) {
        logger->record(LogLevel::Info, "BASE", toText(*base) + " built " + buildingTypeToString(type) + " building at (" + std::to_string(x) + "," + std::to_string(y) + ")");
    }
    return true;
}


bool GameMediator::buildPlayerBuilding(
    GameField& field,
    BuildingType type,
    std::string& message
) {
    PlayerBase* base = field.getPlayerBase();

    if (!base || base->isDestroyed()) {
        message = "Player base is unavailable.";
        return false;
    }

    if (!base->isBuildingResearched(type)) {
        message = "You must research this building first.";
        return false;
    }

    Unit* playerUnit = base->getUnit();

    if (!playerUnit || playerUnit->isDead()) {
        message = "Player unit is unavailable.";
        return false;
    }

    int x = field.getX(playerUnit);
    int y = field.getY(playerUnit);

    if (!field.isCellAvailableForBuilding(x, y)) {
        message = "This cell is not available for building.";
        return false;
    }

    BuildingCost cost = PlayerBase::getBuildCost(type);

    if (!base->hasEnoughResources(cost.swamp, cost.plains)) {
        message = "Not enough resources for this building.";
        return false;
    }

    if (!placeBuilding(field, type, base, playerUnit, x, y)) {
        message = "Failed to place building.";
        return false;
    }

    base->spendResources(cost.swamp, cost.plains);

    message = "Building constructed successfully!";
    return true;
}

void GameMediator::generateEnemyBuildings(
    GameField& field,
    const std::vector<Base*>& enemyBases
) {
    int width = field.getWidth();
    int height = field.getHeight();

    for (int i = 0; i < enemyBases.size(); ++i) {
        Base* enemyBase = enemyBases[i];
        if (!enemyBase || enemyBase->isDestroyed())continue;

        int corner = i + 1;
        bool placed = false;

        for (int attempt = 0; attempt < width * height * 4 && !placed; ++attempt) {
            int x = rand() % width;
            int y = rand() % height;
            bool correctQuarter = false;

            if (corner == 1)correctQuarter = x >= width / 2 && y >= height / 2;
            if (corner == 2)correctQuarter = x >= width / 2 && y < height / 2;
            if (corner == 3)correctQuarter = x < width / 2 && y >= height / 2;
            if (!correctQuarter || !field.isCellAvailableForBuilding(x, y))continue;

            BuildingType type = static_cast<BuildingType>(rand() % 3);

            placed = placeBuilding(field, type, enemyBase, enemyBase->getUnit(), x, y);
        }

        if (!placed) { std::cout << "Warning: could not place a building for " << enemyBase->getName() << "\n"; }
    }
}

//resources
bool GameMediator::collectResource(GameField& field, Unit* unit, std::string& message) {
    if (!unit || unit != field.playerUnit) {
        message = "Only the player can collect resources.";
        return false;
    }
    int x = field.getX(unit);
    int y = field.getY(unit);
    if (x < 0 || y < 0) {
        message = "Player unit is not on the field.";
        return false;
    }

    Terrain* terrain = field.getTerrainAt(x, y);
    PlayerBase* playerBase = field.getPlayerBase();

    if (!terrain || !playerBase) {
        message = "Resources can only be collected on plains or swamp.";
        return false;
    }

    switch (terrain->getResourceType()) {
    case ResourceType::Swamp:
        playerBase->addSwampResource();
        message = "Collected 1 swamp resource.";
        return true;

    case ResourceType::Plains:
        playerBase->addPlainsResource();
        message = "Collected 1 plains resource.";
        return true;

    case ResourceType::None:
        break;
    }
    message = "Resources can only be collected on plains or swamp.";
    return false;
}

//units
bool GameMediator::createUnit(
    GameField& field,
    Base* base,
    UnitFactory* factory,
    int x,
    int y
) {
    if (base == nullptr || factory == nullptr) return false;
    if (base->isDestroyed() || base->getCurrentUnitsCount() >= base->getMaxUnits()) {
        logger->record(LogLevel::Warning, "BASE", toText(*base) + " cannot create a unit (the base is destroyed or already has its unit)");
        return false;
    }
    auto newUnit = factory->create();
    if (newUnit == nullptr) return false;

    Unit* newUnitPtr = newUnit.get();

    if (!field.addUnit(std::move(newUnit), x, y)) return false;

    base->setUnit(newUnitPtr);

    if (base->getUnit() != newUnitPtr) {
        field.removeUnit(newUnitPtr);
        return false;
    }
    if (base->isPlayerControlled())field.setPlayerUnit(newUnitPtr);

    logger->record(LogLevel::Info, "BASE", toText(*base) + " created unit " + toText(*newUnitPtr) + " at (" + std::to_string(x) + "," + std::to_string(y) + ")");
    return true;
}

bool GameMediator::produceUnit(GameField& field, Base* base, UnitFactory* factory) {
    if (base == nullptr || factory == nullptr) return false;

    int baseX = field.getX(base);
    int baseY = field.getY(base);
    if (baseX < 0 || baseY < 0) return false;

    const int dx[] = { 1, 0, -1, 0 };
    const int dy[] = { 0, 1, 0, -1 };

    for (int i = 0; i < 4; ++i) {
        int x = baseX + dx[i];
        int y = baseY + dy[i];

        if (x < 0 || x >= field.getWidth() || y < 0 || y >= field.getHeight()) continue;
        if (field.getUnitAt(x, y) != nullptr || field.getBaseAt(x, y) != nullptr) continue;

        Terrain* terrain = field.getTerrainAt(x, y);
        if (terrain != nullptr && !terrain->canEnter()) continue;

        return createUnit(field, base, factory, x, y);
    }
    logger->record(LogLevel::Warning, "BASE", toText(*base) + " cannot produce a unit: no free cell next to it");
    return false;
}

MoveResult GameMediator::moveUnit(GameField& field, Unit* unit, int newX, int newY) {
    if (!unit || unit->isDead()) return {};
    if (newX < 0 || newX >= field.getWidth() || newY < 0 || newY >= field.getHeight()) return refuseMove(unit, newX, newY, "the cell is outside the field");
    if (field.getUnitAt(newX, newY) != nullptr) return refuseMove(unit, newX, newY, "the cell is occupied");

    Terrain* currentTerrain = field.getTerrainAt(newX, newY);

    if (!currentTerrain || !currentTerrain->canEnter()) return refuseMove(unit, newX, newY, "the terrain cannot be entered");
    if (!field.relocateUnit(unit, newX, newY)) return refuseMove(unit, newX, newY, "the cell is unavailable");

    unit->setInSwamp(currentTerrain->getType() == TerrainType::Swamp);
    logger->record(LogLevel::Info, "UNIT", toText(*unit) + " moved to (" + std::to_string(newX) + "," + std::to_string(newY) + ")");
    if (currentTerrain->getType() == TerrainType::Swamp) {
        logger->record(LogLevel::Info, "ENV", toText(*unit) + " entered the swamp at (" + std::to_string(newX) + "," + std::to_string(newY) + "): armor does not protect there");
    }
    MoveResult result;
    result.success = true;
    result.message = interactWithNeutralObject(field, unit, newX, newY);
    return result;
}
bool GameMediator::attackUnit(GameField& field, Unit* attacker, Unit* target) {
    if (!attacker || !target || attacker->isDead() || target->isDead())return false;
    int distance = field.getDistance(attacker, target);
    if (distance > attacker->getRange()) {
        std::cout << attacker->getType() << " #" << attacker->getId() << " can't hit " << target->getType() << " #" << target->getId() << " too far (Current distance: " << distance << ", Max range: " << attacker->getRange() << ")\n";
        logger->record(LogLevel::Warning, "COMBAT", toText(*attacker) + " cannot hit " + toText(*target) + ": too far (distance " + std::to_string(distance) + ", range " + std::to_string(attacker->getRange()) + ")");
        return false;
    }
    const Terrain* targetTerrain = field.getTerrainAt(field.getX(target), field.getY(target));
    bool ignoreArmor = targetTerrain != nullptr && targetTerrain->ignoresArmor();
    Base* targetBase = findBaseOfUnit(field, target);
    logger->record(LogLevel::Info, "UNIT", toText(*attacker) + " attacks " + toText(*target));

    int healthBefore = target->getHealthValue();
    target->takeDamage(attacker->getAttackValue(), true, ignoreArmor);
    int healthAfterHit = target->getHealthValue();
    logger->record(LogLevel::Info, "COMBAT", toText(*attacker) + " deals " + std::to_string(healthBefore - healthAfterHit) + " damage to " + toText(*target));

    bool wasBleeding = target->getBleedingStatus();
    bool wasCursed = target->getCursedStatus();
    attacker->onHit(target, ignoreArmor);
    logAttackEffects(attacker, target, healthAfterHit, wasBleeding, wasCursed);
    logDestruction(target, targetBase);
    return true;
}

bool GameMediator::attackBuilding(GameField& field, Unit* attacker, Building* building) {
    if (!attacker || !building || building->isDestroyed() || attacker->isDead())return false;
    int distance = field.getDistance(attacker, building);
    if (distance > attacker->getRange()) {
        std::cout << attacker->getType() << " #" << attacker->getId() << " can't hit " << buildingTypeToString(building->getType()) << " building (Current distance: " << distance << ", Max range: " << attacker->getRange() << ")\n";
        logger->record(LogLevel::Warning, "COMBAT", toText(*attacker) + " cannot hit the " + buildingTypeToString(building->getType()) + " building: too far (distance " + std::to_string(distance) + ", range " + std::to_string(attacker->getRange()) + ")");
        return false;
    }
    logger->record(LogLevel::Info, "UNIT", toText(*attacker) + " attacks the " + buildingTypeToString(building->getType()) + " building");
    int healthBefore = building->getHealth();
    building->takeDamage(attacker->getAttackValue());
    logger->record(LogLevel::Info, "COMBAT", toText(*attacker) + " deals " + std::to_string(healthBefore - building->getHealth()) + " damage to the " + buildingTypeToString(building->getType()) + " building, HP " + std::to_string(building->getHealth()));
    if (building->isDestroyed()) {
        logger->record(LogLevel::Alert, "COMBAT", std::string(buildingTypeToString(building->getType())) + " building destroyed!");
    }
    std::cout << attacker->getType() << " #" << attacker->getId() << " attacks " << buildingTypeToString(building->getType()) << " building!\n" << buildingTypeToString(building->getType()) << " building remaining HP: " << building->getHealth() << '\n';
    return true;
}

std::string GameMediator::interactWithNeutralObject(GameField& field, Unit* unit, int x, int y) {
    if (!unit)return "";
    if (x < 0 || x >= field.width || y < 0 || y >= field.height)return "";
    if (!field.neutralObjects[y][x])return "";
    NeutralObject* object = field.neutralObjects[y][x].get();
    std::string message = object->apply(unit);
    logger->record(LogLevel::Info, "ENV", toText(*unit) + " activated " + toText(*object) + ": " + message);
    if (unit->isDead()) logger->record(LogLevel::Alert, "ENV", "Unit " + toText(*unit) + " was killed by " + toText(*object));
    if (field.neutralObjects[y][x]->disappearsAfterUse())field.neutralObjects[y][x].reset();
    return message;
}

int GameMediator::healAtBase(GameField& field, Base* base) {
    if (base == nullptr) return 0;

    Unit* unit = base->getUnit();

    if (unit == nullptr || unit->isDead() || field.getX(unit) != field.getX(base) || field.getY(unit) != field.getY(base)) {
        base->resetHealVisit();
        return 0;
    }
    if (!base->canHeal()) return 0;
    if (unit->getHealthValue() * 2 >= unit->getMaxHealthValue()) return 0;

    int lostHealth = unit->getMaxHealthValue() - unit->getHealthValue();
    int healAmount = lostHealth / 2;

    if (healAmount <= 0) return 0;

    int restored = unit->heal(healAmount);

    if (restored > 0) {
        base->registerHeal();
        base->startPowerSurge();
        logger->record(LogLevel::Info, "UNIT", toText(*unit) + " healed at base " + base->getName() + ", +" + std::to_string(restored) + " HP");
    }
    return restored;
}

void GameMediator::removeDeadUnits(GameField& field) {
    std::vector<Unit*> deadUnits;

    for (const auto& unit : field.units) {
        if (unit->isDead()) {
            deadUnits.push_back(unit.get());
        }
    }
    for (Unit* unit : deadUnits) {
        logger->record(LogLevel::Info, "UNIT", toText(*unit) + " removed from the field");
        field.removeUnit(unit);
    }
}

void GameMediator::removeDestroyedBuildings(GameField& field) {
    std::vector<Building*> destroyedBuildings;

    for (const auto& building : field.buildings) {
        if (building->isDestroyed()) {
            destroyedBuildings.push_back(building.get());
        }
    }

    for (Building* building : destroyedBuildings) {
        field.removeBuilding(building);
    }
}

void GameMediator::resolveDeaths(GameField& field) {
    removeDeadUnits(field);
    removeDestroyedBuildings(field);
}

bool GameMediator::isEnemyBuilding(GameField& field, Unit* attacker, Building* building) {
    if (!building || building->isDestroyed())return false;

    Base* owner = building->getOwnerBase();
    if (!owner)return false;

    bool attackerIsPlayer = attacker == field.getPlayerUnit();
    return owner->isPlayerControlled() != attackerIsPlayer;
}

std::vector<AttackTarget> GameMediator::getTargetsInRange(GameField& field, Unit* attacker) {
    std::vector<AttackTarget> targets;
    if (!attacker)return targets;

    //units in range
    for (Unit* unit : field) {
        if (unit != attacker && !unit->isDead() && field.getDistance(attacker, unit) <= attacker->getRange()) {
            targets.push_back({ unit, nullptr });
        }
    }

    //buildings in range
    for (const auto& building : field.getBuildings()) {
        if (isEnemyBuilding(field, attacker, building.get()) && field.getDistance(attacker, building.get()) <= attacker->getRange()) {
            targets.push_back({ nullptr, building.get() });
        }
    }
    return targets;
}

Building* GameMediator::findBuildingInRange(GameField& field, Unit* attacker) {
    if (!attacker)return nullptr;

    for (const auto& building : field.getBuildings()) {
        if (isEnemyBuilding(field, attacker, building.get()) && field.getDistance(attacker, building.get()) <= attacker->getRange()) {
            return building.get();
        }
    }

    return nullptr;
}

GameState GameMediator::getGameState(GameField& field) {
    PlayerBase* playerBase = field.getPlayerBase();

    if (!playerBase || playerBase->isDestroyed()) return GameState::Defeat;

    for (const auto& base : field.getBases()) {
        if (!base->isPlayerControlled() && !base->isDestroyed()) {
            return GameState::Running;
        }
    }

    return GameState::Victory;
}
