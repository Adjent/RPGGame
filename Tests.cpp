#include "Tests.h"

#include <iostream>
#include <memory>
#include <string>
#include <cstdlib>

#include "GameField.h"
#include "UnitFactory.h"
#include "TerrainProxy.h"
#include "Plains.h"
#include "Swamp.h"
#include "Mountains.h"
#include "AggressiveStrategy.h"
#include "DefensiveStrategy.h"
#include "PowerSurgeStrategy.h"
#include "PlayerBase.h"
#include "Building.h"
#include "BuildingFactory.h"

using namespace std;

namespace {
    struct TestResults {
        int passed = 0;
        int failed = 0;
    };

    void check(const string& name, bool condition, TestResults& results) {
        if (condition) {
            cout << "[PASS] " << name << "\n";
            results.passed++;
        }
        else {
            cout << "[FAIL] " << name << "\n";
            results.failed++;
        }
    }

    void printSummary(const TestResults& results) {
        cout << "Passed: " << results.passed << "\n";
        cout << "Failed: " << results.failed << "\n";
    }

    int countUnits(const GameField& field) {
        int count = 0;
        for (Unit* unit : field) {
            if (unit != nullptr)
                count++;
        }
        return count;
    }


    void testResourcesAndBuildings(const vector<UnitFactory*>& factories) {
        cout << "\n<<< PLAYER RESOURCES AND BUILDINGS >>>\n";
        TestResults results;
        if (factories.empty() || !factories[0]) { check("Factory available", false, results); printSummary(results); return; }

        GameField field(9, 9, 4);
        field.generateTerrain();
        auto playerBase = make_unique<PlayerBase>("Player", BaseColor::Red);
        PlayerBase* base = playerBase.get();
        check("Player base can be added", field.addBase(std::move(playerBase), 0, 0), results);

        int ux = -1, uy = -1;
        for (int y = 0; y < field.getHeight() && ux == -1; ++y)
            for (int x = 0; x < field.getWidth(); ++x)
                if (field.getTerrainAt(x, y) && field.getTerrainAt(x, y)->getSymbol() == '.' && field.getBaseAt(x, y) == nullptr) { ux = x; uy = y; break; }
        auto unit = factories[0]->create();
        Unit* rawUnit = unit.get();
        bool unitAdded = ux >= 0 && field.addUnit(std::move(unit), ux, uy);
        if (unitAdded) { base->setUnit(rawUnit, false); field.setPlayerUnit(rawUnit); }
        check("Player unit connected to PlayerBase", unitAdded && base->getUnit() == rawUnit, results);
        if (!unitAdded) {
            printSummary(results);
            return;
        }
        int originalAttack = rawUnit->getAttackValue();
        int originalArmor = rawUnit->getArmorValue();

        int unresearchedX = -1, unresearchedY = -1;
        for (int y = 0; y < field.getHeight() && unresearchedX == -1; ++y)
            for (int x = 0; x < field.getWidth(); ++x)
                if (field.isCellAvailableForBuilding(x, y)) { unresearchedX = x; unresearchedY = y; break; }
        string message;
        check("Unresearched building cannot be constructed",
            !field.buildPlayerBuilding(BuildingType::Hospital, unresearchedX, unresearchedY, message), results);

        base->addSwampResource(2);
        check("Collecting resources does not unlock buildings automatically", !base->isBuildingResearched(BuildingType::Armorsmith) && !base->isBuildingResearched(BuildingType::Hospital), results);
        check("Armorsmith research costs 2 swamp resources", base->researchBuilding(BuildingType::Armorsmith) && base->getSwampResources() == 0, results);
        base->addSwampResource(1);
        base->addPlainsResource(1);
        check("Hospital research costs 1 swamp and 1 plains", base->researchBuilding(BuildingType::Hospital) && base->getSwampResources() == 0 && base->getPlainsResources() == 0, results);
        int beforeMax = rawUnit->getMaxHealthValue();
        int beforeHP = rawUnit->getHealthValue();
        int bx = field.getX(rawUnit);
        int by = field.getY(rawUnit);
        int swampBeforeFailedBuild = base->getSwampResources();
        int plainsBeforeFailedBuild = base->getPlainsResources();
        check("Insufficient resources prevent construction",
            !field.buildPlayerBuilding(BuildingType::Hospital, bx, by, message) &&
            base->getSwampResources() == swampBeforeFailedBuild &&
            base->getPlainsResources() == plainsBeforeFailedBuild, results);
        base->addSwampResource(2);
        base->addPlainsResource(2);
        bool built = field.buildPlayerBuilding(BuildingType::Hospital, bx, by, message);
        check("Researched Hospital can be built for 2+2 resources", built && base->getSwampResources() == 0 && base->getPlainsResources() == 0, results);
        check("Hospital increases current and maximum HP", built && rawUnit->getMaxHealthValue() == beforeMax + 10 && rawUnit->getHealthValue() == beforeHP + 10, results);
        Building* hospital = field.getBuildingAt(bx, by);
        check("An occupied building cell cannot be built on again",
            !field.buildPlayerBuilding(BuildingType::Hospital, bx, by, message), results);
        rawUnit->takeDamage(20, false, true);
        int hpBeforeHospitalDestroyed = rawUnit->getHealthValue();
        if (hospital)
            hospital->takeDamage(200);

        check("Destroyed hospital removes max HP bonus but keeps current HP",
            hospital &&
            hospital->isDestroyed() &&
            rawUnit->getMaxHealthValue() == beforeMax &&
            rawUnit->getHealthValue() == hpBeforeHospitalDestroyed,
            results);

        field.removeDestroyedBuildings();

        check("Destroyed building is removed from the map",
            field.getBuildingAt(bx, by) == nullptr,
            results);

        check("Destroyed building cell becomes available",
            field.isCellAvailableForBuilding(bx, by),
            results);
        check("Destroyed hospital removes max HP bonus but keeps current HP",
            hospital && hospital->isDestroyed() &&
            rawUnit->getMaxHealthValue() == beforeMax &&
            rawUnit->getHealthValue() == hpBeforeHospitalDestroyed, results);
        check("Destroyed building is removed from the map",
            field.getBuildingAt(bx, by) == nullptr,
            results);

        check("Destroyed building cell becomes available",
            field.isCellAvailableForBuilding(bx, by),
            results);

        // Weaponsmith research
        base->addPlainsResource(2);

        check("Weaponsmith research costs 2 plains resources",
            base->researchBuilding(BuildingType::Weaponsmith) &&
            base->getPlainsResources() == 0,
            results);

        // Строим Weaponsmith на позиции игрока
        base->addPlainsResource(5);

        int attackBeforeBuilding = rawUnit->getAttackValue();

        bool weaponBuilt = field.buildPlayerBuilding(
            BuildingType::Weaponsmith, bx, by, message
        );

        check("Weaponsmith construction costs 5 plains and gives +5 attack",
            weaponBuilt &&
            rawUnit->getAttackValue() == attackBeforeBuilding + 5 &&
            base->getPlainsResources() == 0,
            results);

        Building* weaponsmith = field.getBuildingAt(bx, by);

        if (weaponsmith)
            weaponsmith->takeDamage(200);

        field.removeDestroyedBuildings();

        base->addSwampResource(5);

        int armorBeforeBuilding = rawUnit->getArmorValue();

        bool armorBuilt = field.buildPlayerBuilding(
            BuildingType::Armorsmith, bx, by, message
        );

        check("Armorsmith construction costs 5 swamp and gives +5 armor",
            armorBuilt &&
            rawUnit->getArmorValue() == armorBeforeBuilding + 5 &&
            base->getSwampResources() == 0,
            results);

        GameField copied(field);
        check("GameField copy preserves PlayerBase resources", copied.getPlayerBase() && copied.getPlayerBase()->getSwampResources() == base->getSwampResources() && copied.getPlayerBase()->getPlainsResources() == base->getPlainsResources(), results);
        check("GameField copy preserves buildings", copied.getBuildings().size() == field.getBuildings().size(), results);
        check("GameField copy preserves researched building types", copied.getPlayerBase() && copied.getPlayerBase()->isBuildingResearched(BuildingType::Hospital) && copied.getPlayerBase()->isBuildingResearched(BuildingType::Weaponsmith) && copied.getPlayerBase()->isBuildingResearched(BuildingType::Armorsmith), results);
        check("Copied unit preserves building-modified stats without double bonuses",
            copied.getPlayerBase() && copied.getPlayerBase()->getUnit() &&
            copied.getPlayerBase()->getUnit()->getAttackValue() == rawUnit->getAttackValue() &&
            copied.getPlayerBase()->getUnit()->getArmorValue() == rawUnit->getArmorValue() &&
            copied.getPlayerBase()->getUnit()->getMaxHealthValue() == rawUnit->getMaxHealthValue(),
            results);
        check("Copied PlayerBase is a separate object",
            copied.getPlayerBase() != base, results);
        check("Copied PlayerBase is connected to copied Unit",
            copied.getPlayerBase() && copied.getPlayerBase()->getUnit() &&
            copied.getPlayerBase()->getUnit() != rawUnit, results);

        Unit* copiedPlayerUnit = copied.getPlayerBase() ? copied.getPlayerBase()->getUnit() : nullptr;
        if (copiedPlayerUnit) {
            copiedPlayerUnit->takeDamage(100000, false, true);
            bool copiedBuildingsDestroyed = true;
            for (const auto& building : copied.getBuildings()) {
                if (!building->isDestroyed()) copiedBuildingsDestroyed = false;
            }
            check("Copied unit death notifies copied base and copied buildings",
                copied.getPlayerBase()->isDestroyed() && copiedBuildingsDestroyed, results);
            check("Copied observer events do not affect original base",
                !base->isDestroyed() && base->getUnit() == rawUnit, results);
        }

        GameField assigned(3, 3, 2);
        assigned = field;
        check("Copy assignment preserves bases, units and buildings",
            assigned.getPlayerBase() && assigned.getPlayerBase() != base &&
            assigned.getPlayerBase()->getUnit() &&
            assigned.getPlayerBase()->getUnit() != rawUnit &&
            assigned.getBuildings().size() == field.getBuildings().size(), results);

        Unit* assignedUnit = assigned.getPlayerBase() ? assigned.getPlayerBase()->getUnit() : nullptr;
        if (assignedUnit) {
            assignedUnit->takeDamage(100000, false, true);
            check("Observer links are restored after copy assignment",
                assigned.getPlayerBase()->isDestroyed() && !base->isDestroyed(), results);
        }

        GameField moveSource(field);
        GameField moved(std::move(moveSource));
        check("Move constructor transfers buildings and base",
            moved.getPlayerBase() && moved.getPlayerBase()->getUnit() &&
            moved.getBuildings().size() == field.getBuildings().size(), results);

        GameField moveAssigned(2, 2, 2);
        moveAssigned = std::move(moved);
        check("Move assignment transfers buildings and base",
            moveAssigned.getPlayerBase() && moveAssigned.getPlayerBase()->getUnit() &&
            moveAssigned.getBuildings().size() == field.getBuildings().size(), results);

        Unit* movedUnit = moveAssigned.getPlayerBase() ? moveAssigned.getPlayerBase()->getUnit() : nullptr;
        if (movedUnit) {
            movedUnit->takeDamage(100000, false, true);
            bool movedBuildingsDestroyed = true;
            for (const auto& building : moveAssigned.getBuildings()) {
                if (!building->isDestroyed()) movedBuildingsDestroyed = false;
            }
            check("Observer links remain valid after moving GameField",
                moveAssigned.getPlayerBase()->isDestroyed() && movedBuildingsDestroyed &&
                !base->isDestroyed(), results);
        }

        int plainsBeforeCollect = base->getPlainsResources();
        string collectMessage;
        bool collected = field.collectResource(rawUnit, collectMessage);
        check("Collected resource is immediately added to PlayerBase",
            collected && base->getPlainsResources() == plainsBeforeCollect + 1, results);
        bool collectedAgain = field.collectResource(rawUnit, collectMessage);
        check("Resource collection on a cell is unlimited",
            collectedAgain && base->getPlainsResources() == plainsBeforeCollect + 2, results);
        auto nonPlayerUnit = factories[0]->create();
        int resourcesBeforeEnemyAttempt = base->getPlainsResources();
        check("Non-player unit cannot collect resources",
            !field.collectResource(nonPlayerUnit.get(), collectMessage) &&
            base->getPlainsResources() == resourcesBeforeEnemyAttempt, results);
        rawUnit->takeDamage(100000, false, true);
        bool allBuildingsDestroyed = true;
        for (const auto& building : field.getBuildings()) if (!building->isDestroyed()) allBuildingsDestroyed = false;
        check("Base destruction notifies and destroys its buildings",
            base->isDestroyed() && allBuildingsDestroyed, results);
        check("Destroyed buildings remove their unit bonuses",
            rawUnit->getAttackValue() == originalAttack &&
            rawUnit->getArmorValue() == originalArmor &&
            rawUnit->getMaxHealthValue() == beforeMax, results);
        printSummary(results);
    }

    void testUnitFactories(const vector<UnitFactory*>& factories) {
        cout << "\n<<< UNIT FACTORIES AND CLONING >>>\n";
        TestResults results;

        check("At least one unit factory is available", !factories.empty(), results);

        vector<int> createdIds;
        int testedFactories = 0;

        for (size_t i = 0; i < factories.size(); ++i) {
            if (factories[i] == nullptr) {
                check("Factory " + to_string(i + 1) + " is not null", false, results);
                continue;
            }

            unique_ptr<Unit> unit = factories[i]->create();
            bool created = unit != nullptr;
            check("Factory " + to_string(i + 1) + " creates a unit", created, results);

            if (!created)
                continue;

            testedFactories++;
            check("Created unit has a type", !unit->getType().empty(), results);
            check("Created unit has positive health", unit->getHealthValue() > 0, results);
            check("Created unit has positive maximum health", unit->getMaxHealthValue() > 0, results);

            bool uniqueId = true;
            for (int id : createdIds) {
                if (id == unit->getId()) uniqueId = false;
            }
            createdIds.push_back(unit->getId());
            check("Factory gives a unique unit ID", uniqueId, results);

            unique_ptr<Unit> copiedUnit = unit->clone();
            check("Unit clone is created", copiedUnit != nullptr, results);

            if (copiedUnit) {
                check("Unit clone preserves type and ID",
                    copiedUnit->getType() == unit->getType() &&
                    copiedUnit->getId() == unit->getId(), results);

                check("Unit clone preserves stats",
                    copiedUnit->getHealthValue() == unit->getHealthValue() &&
                    copiedUnit->getMaxHealthValue() == unit->getMaxHealthValue() &&
                    copiedUnit->getAttackValue() == unit->getAttackValue() &&
                    copiedUnit->getArmorValue() == unit->getArmorValue(), results);

                int originalHealth = unit->getHealthValue();
                copiedUnit->takeDamage(1, false, true);
                check("Changing cloned unit does not change original",
                    unit->getHealthValue() == originalHealth, results);
            }
        }

        check("Every supplied unit factory was tested",
            testedFactories == static_cast<int>(factories.size()), results);

        if (!factories.empty() && factories[0] != nullptr) {
            GameField field(8, 8, 4);
            field.populate(factories[0], 3);
            check("GameField populate creates requested units",
                field.getUnitsCount() == 3 && countUnits(field) == 3, results);
        }

        printSummary(results);
    }

    void testBuildingFactory() {
        cout << "\n<<< BUILDING FACTORY AND CLONING >>>\n";
        TestResults results;

        auto hospital = BuildingFactory::create(BuildingType::Hospital, nullptr, nullptr);
        auto weaponsmith = BuildingFactory::create(BuildingType::Weaponsmith, nullptr, nullptr);
        auto armorsmith = BuildingFactory::create(BuildingType::Armorsmith, nullptr, nullptr);

        check("Factory creates Hospital",
            hospital != nullptr && hospital->getType() == BuildingType::Hospital, results);
        check("Factory creates Weaponsmith",
            weaponsmith != nullptr && weaponsmith->getType() == BuildingType::Weaponsmith, results);
        check("Factory creates Armorsmith",
            armorsmith != nullptr && armorsmith->getType() == BuildingType::Armorsmith, results);

        auto invalid = BuildingFactory::create(
            static_cast<BuildingType>(999), nullptr, nullptr);
        check("Factory rejects unknown building type", invalid == nullptr, results);

        if (hospital) {
            check("New building starts with 200 HP", hospital->getHealth() == 200, results);
            hospital->takeDamage(50);
            check("Building takes non-lethal damage",
                hospital->getHealth() == 150 && !hospital->isDestroyed(), results);

            auto hospitalCopy = hospital->clone(nullptr, nullptr);
            check("Building clone preserves type and health",
                hospitalCopy && hospitalCopy->getType() == BuildingType::Hospital &&
                hospitalCopy->getHealth() == 150 && !hospitalCopy->isDestroyed(), results);

            if (hospitalCopy) {
                check("Building clone is a separate object",
                    hospitalCopy.get() != hospital.get(), results);
                hospitalCopy->takeDamage(50);
                check("Changing building clone does not change original",
                    hospital->getHealth() == 150 && hospitalCopy->getHealth() == 100, results);
            }
        }

        if (weaponsmith) {
            weaponsmith->takeDamage(200);
            check("Building is destroyed at zero HP",
                weaponsmith->isDestroyed() && weaponsmith->getHealth() == 0, results);
            auto destroyedCopy = weaponsmith->clone(nullptr, nullptr);
            check("Building clone preserves destroyed state",
                destroyedCopy && destroyedCopy->isDestroyed() &&
                destroyedCopy->getHealth() == 0, results);
        }

        if (armorsmith) {
            auto armorCopy = armorsmith->clone(nullptr, nullptr);
            check("Clone of living building remains alive",
                armorCopy && !armorCopy->isDestroyed() &&
                armorCopy->getHealth() == 200, results);
        }

        printSummary(results);
    }

    void testTerrain() {
        cout << "\n<<< TERRAIN AND TERRAIN PROXY >>>\n";
        TestResults results;

        TerrainProxy plains(make_unique<Plains>(), true);
        TerrainProxy swamp(make_unique<Swamp>(), true);
        TerrainProxy mountains(make_unique<Mountains>(), false);

        check("Plains symbol and movement",
            plains.getSymbol() == '.' && plains.canEnter(),
            results);

        check("Plains does not ignore armor",
            !plains.ignoresArmor(),
            results);

        check("Swamp symbol and movement",
            swamp.getSymbol() == '~' && swamp.canEnter(),
            results);

        check("Swamp ignores armor",
            swamp.ignoresArmor(),
            results);

        check("Mountains symbol",
            mountains.getSymbol() == '^',
            results);

        check("Mountains block movement",
            !mountains.canEnter(),
            results);

        unique_ptr<Terrain> copiedTerrain = swamp.clone();
        check("TerrainProxy clone preserves terrain properties",
            copiedTerrain != nullptr &&
            copiedTerrain->getSymbol() == '~' &&
            copiedTerrain->ignoresArmor() &&
            copiedTerrain->canEnter(),
            results);

        GameField generatedField(12, 12, 1);
        generatedField.generateTerrain();

        int plainsCount = 0;
        int swampCount = 0;
        int mountainCount = 0;
        bool allCellsGenerated = true;

        for (int y = 0; y < generatedField.getHeight(); ++y) {
            for (int x = 0; x < generatedField.getWidth(); ++x) {
                Terrain* terrain = generatedField.getTerrainAt(x, y);
                if (terrain == nullptr) {
                    allCellsGenerated = false;
                    continue;
                }
                if (terrain->getSymbol() == '.') plainsCount++;
                else if (terrain->getSymbol() == '~') swampCount++;
                else if (terrain->getSymbol() == '^') mountainCount++;
            }
        }

        check("Terrain generation fills the entire map",
            allCellsGenerated,
            results);
        check("Generated map contains plains, swamp and mountains",
            plainsCount > 0 && swampCount > 0 && mountainCount > 0,
            results);
        printSummary(results);
    }

    void testNeutralObjects(const vector<UnitFactory*>& factories) {
        cout << "\n<<< NEUTRAL OBJECTS >>>\n";
        TestResults results;

        if (factories.empty() || factories[0] == nullptr) {
            check("Factory available for neutral object tests", false, results);
            printSummary(results);
            return;
        }

        auto healingUnit = factories[0]->create();
        healingUnit->takeDamage(50, false, true);
        int oldHealth = healingUnit->getHealthValue();

        HealingObject healing;
        string healingMessage = healing.apply(healingUnit.get());

        check("Healing object restores health",
            healingUnit->getHealthValue() > oldHealth &&
            !healingMessage.empty(),
            results);
        check("Healing object disappears after use",
            healing.disappearsAfterUse(),
            results);

        auto trapUnit = factories[0]->create();
        int trapOldHealth = trapUnit->getHealthValue();

        TrapObject trap;
        string trapMessage = trap.apply(trapUnit.get());

        check("Trap applies damage and returns a message",
            trapUnit->getHealthValue() < trapOldHealth &&
            !trapMessage.empty(),
            results);
        check("Trap remains after activation",
            !trap.disappearsAfterUse(),
            results);
        int healthAfterFirstTrap = trapUnit->getHealthValue();
        trap.apply(trapUnit.get());
        check("Persistent trap can activate again",
            trapUnit->getHealthValue() < healthAfterFirstTrap, results);

        auto armorUnit = factories[0]->create();
        int oldArmor = armorUnit->getArmorValue();
        ArmorUpgradeObject armorUpgrade;
        string armorMessage = armorUpgrade.apply(armorUnit.get());

        check("Armor upgrade increases armor by 3",
            armorUnit->getArmorValue() == oldArmor + 3 &&
            !armorMessage.empty(),
            results);

        auto weaponUnit = factories[0]->create();
        int oldAttack = weaponUnit->getAttackValue();

        WeaponUpgradeObject weaponUpgrade;
        string weaponMessage = weaponUpgrade.apply(weaponUnit.get());

        check("Weapon upgrade increases attack by 5",
            weaponUnit->getAttackValue() == oldAttack + 5 &&
            !weaponMessage.empty(),
            results);
        check("One-use upgrades disappear after use",
            armorUpgrade.disappearsAfterUse() &&
            weaponUpgrade.disappearsAfterUse(),
            results);

        auto healingCopy = healing.clone();
        auto trapCopy = trap.clone();
        auto armorCopy = armorUpgrade.clone();
        auto weaponCopy = weaponUpgrade.clone();
        check("Neutral object clones preserve symbols",
            healingCopy && trapCopy && armorCopy && weaponCopy &&
            healingCopy->getSymbol() == healing.getSymbol() &&
            trapCopy->getSymbol() == trap.getSymbol() &&
            armorCopy->getSymbol() == armorUpgrade.getSymbol() &&
            weaponCopy->getSymbol() == weaponUpgrade.getSymbol(), results);
        check("Neutral object clones preserve disappearance rules",
            healingCopy && trapCopy && armorCopy && weaponCopy &&
            healingCopy->disappearsAfterUse() && !trapCopy->disappearsAfterUse() &&
            armorCopy->disappearsAfterUse() && weaponCopy->disappearsAfterUse(), results);

        printSummary(results);
    }

    void testStrategies(const vector<UnitFactory*>& factories) {
        cout << "\n<<< MOVEMENT STRATEGIES >>>\n";
        TestResults results;

        if (factories.empty() || factories[0] == nullptr) {
            check("Factory available for strategy tests", false, results);
            printSummary(results);
            return;
        }

        GameField defensiveField(9, 9, 3);
        defensiveField.generateTerrain();

        auto defensiveEnemyOwner = factories[0]->create();
        auto defensivePlayerOwner = factories[0]->create();
        Unit* defensiveEnemy = defensiveEnemyOwner.get();
        Unit* defensivePlayer = defensivePlayerOwner.get();

        bool defensiveUnitsAdded =
            defensiveField.addUnit(std::move(defensiveEnemyOwner), 3, 3) &&
            defensiveField.addUnit(std::move(defensivePlayerOwner), 7, 7);

        check("Units placed for Defensive Strategy",
            defensiveUnitsAdded,
            results);

        if (defensiveUnitsAdded) {
            DefensiveStrategy defensive;
            int playerHealth = defensivePlayer->getHealthValue();

            ActionResult result =
                defensive.execute(defensiveEnemy, defensivePlayer,
                    &defensiveField, 1, 3);

            check("Defensive strategy does not attack the player",
                result.type != ActionType::Attack &&
                defensivePlayer->getHealthValue() == playerHealth,
                results);
        }

        GameField combatField(7, 7, 3);
        combatField.generateTerrain();

        auto enemyOwner = factories[0]->create();
        auto playerOwner = factories[0]->create();

        Unit* enemy = enemyOwner.get();
        Unit* player = playerOwner.get();

        bool combatUnitsAdded =
            combatField.addUnit(std::move(enemyOwner), 2, 2) &&
            combatField.addUnit(std::move(playerOwner), 3, 2);

        check("Units placed for combat strategies",
            combatUnitsAdded,
            results);

        if (combatUnitsAdded) {
            AggressiveStrategy aggressive;
            int playerHealth = player->getHealthValue();

            ActionResult aggressiveResult =
                aggressive.execute(enemy, player, &combatField, 0, 0);

            check("Aggressive strategy attacks or attempts movement",
                aggressiveResult.type == ActionType::Attack ||
                aggressiveResult.type == ActionType::Move,
                results);

            if (aggressiveResult.type == ActionType::Attack) {
                check("Aggressive attack damages the player",
                    player->getHealthValue() < playerHealth,
                    results);
            }

            GameField surgeField(7, 7, 2);
            surgeField.generateTerrain();

            auto surgeEnemyOwner = factories[0]->create();
            auto surgePlayerOwner = factories[0]->create();

            Unit* surgeEnemy = surgeEnemyOwner.get();
            Unit* surgePlayer = surgePlayerOwner.get();

            bool surgeUnitsAdded =
                surgeField.addUnit(std::move(surgeEnemyOwner), 2, 2) &&
                surgeField.addUnit(std::move(surgePlayerOwner), 3, 2);

            check("Units placed for Power Surge",
                surgeUnitsAdded,
                results);

            if (surgeUnitsAdded) {
                PowerSurgeStrategy powerSurge;

                ActionResult surgeResult =
                    powerSurge.execute(
                        surgeEnemy,
                        surgePlayer,
                        &surgeField,
                        0,
                        0
                    );

                check("Power Surge attacks or waits when player is in range",
                    surgeResult.type == ActionType::Attack ||
                    surgeResult.type == ActionType::Wait,
                    results);
            }
        }

        printSummary(results);
    }

    void testBaseObserver(const vector<UnitFactory*>& factories) {
        cout << "\n<<< BASE AND OBSERVER >>>\n";
        TestResults results;

        if (factories.empty() || factories[0] == nullptr) {
            check("Factory available for base test", false, results);
            printSummary(results);
            return;
        }

        GameField field(5, 5, 3);
        auto baseOwner = make_unique<Base>("Test Base", BaseColor::Red);
        Base* base = baseOwner.get();

        bool baseAdded = field.addBase(std::move(baseOwner), 0, 0);
        check("Base added to field", baseAdded, results);

        if (!baseAdded) {
            printSummary(results);
            return;
        }

        bool unitCreated = base->createUnit(factories[0], field, 1, 0);

        check("Base creates a unit through factory",
            unitCreated &&
            base->getUnit() != nullptr &&
            base->getCurrentUnitsCount() == 1,
            results);

        bool secondUnitCreated = base->createUnit(factories[0], field, 2, 0);
        check("Base cannot exceed its one-unit capacity",
            !secondUnitCreated && base->getCurrentUnitsCount() == 1, results);

        Unit* unit = base->getUnit();

        if (unit == nullptr) {
            printSummary(results);
            return;
        }

        int oldHealth = unit->getHealthValue();
        unit->takeDamage(10, false, true);

        check("Observer receives damage event",
            unit->getHealthValue() < oldHealth &&
            !base->isDestroyed(),
            results);

        unit->takeDamage(100000, false, true);

        check("Observer marks base destroyed after unit death",
            base->isDestroyed() &&
            base->getColor() == BaseColor::Gray &&
            base->getCurrentUnitsCount() == 0 &&
            base->getUnit() == nullptr,
            results);

        field.removeDeadUnits();

        check("Dead unit is removed from field",
            field.getUnitsCount() == 0 &&
            field.isEmpty(),
            results);

        printSummary(results);
    }

    void testRestrictions(const vector<UnitFactory*>& factories) {
        cout << "\n<<< RESTRICTIONS AND SPECIAL CONDITIONS >>>\n";
        TestResults results;

        if (factories.empty() || factories[0] == nullptr) {
            check("Factory available for restriction tests", false, results);
            printSummary(results);
            return;
        }

        GameField field(4, 4, 1);

        bool firstAdded = field.addUnit(factories[0]->create(), 1, 1);
        bool secondAdded = field.addUnit(factories[0]->create(), 2, 2);

        check("First unit fits into available slot", firstAdded, results);
        check("Unit limit prevents adding another unit",
            !secondAdded && field.getUnitsCount() == 1,
            results);

        GameField placementField(4, 4, 3);
        bool occupiedFirst = placementField.addUnit(factories[0]->create(), 1, 1);
        bool occupiedCellAdded = placementField.addUnit(factories[0]->create(), 1, 1);
        bool outsideAdded = placementField.addUnit(factories[0]->create(), 4, 4);

        check("First unit fits into placement field", occupiedFirst, results);
        check("Occupied cell cannot receive another unit",
            !occupiedCellAdded,
            results);
        check("Out-of-bounds placement is rejected",
            !outsideAdded,
            results);
        check("Out-of-bounds unit lookup returns nullptr",
            placementField.getUnitAt(-1, 0) == nullptr &&
            placementField.getUnitAt(4, 4) == nullptr, results);

        auto base1 = make_unique<Base>("Base 1", BaseColor::Red);
        auto base2 = make_unique<Base>("Base 2", BaseColor::Blue);

        bool firstBaseAdded = field.addBase(std::move(base1), 0, 0);
        bool duplicateBaseAdded = field.addBase(std::move(base2), 0, 0);

        check("Two bases cannot occupy the same base position",
            firstBaseAdded && !duplicateBaseAdded,
            results);

        TerrainProxy mountain(make_unique<Mountains>(), false);
        check("Mountain proxy rejects entry",
            !mountain.canEnter(),
            results);

        auto swampArmorUnit = factories[0]->create();
        int normalArmor = swampArmorUnit->getArmorValue();
        swampArmorUnit->setInSwamp(true);
        check("Unit has no armor while standing in swamp",
            swampArmorUnit->getArmorValue() == 0, results);
        swampArmorUnit->setInSwamp(false);
        check("Unit restores normal armor after leaving swamp",
            swampArmorUnit->getArmorValue() == normalArmor, results);

        printSummary(results);
    }

    void testCopyMoveIterators(const vector<UnitFactory*>& factories) {
        cout << "\n<<< COPY, MOVE AND ITERATORS >>>\n";
        TestResults results;

        if (factories.size() < 2 || factories[0] == nullptr || factories[1] == nullptr) {
            check("At least two factories are available", false, results);
            printSummary(results);
            return;
        }

        GameField original(7, 7, 5);
        original.generateTerrain();

        bool firstAdded = original.addUnit(factories[0]->create(), 1, 1);
        bool secondAdded = original.addUnit(factories[1]->create(), 2, 2);

        check("Units added to original field",
            firstAdded && secondAdded,
            results);

        if (!firstAdded || !secondAdded) {
            printSummary(results);
            return;
        }

        check("Iterator visits every unit",
            countUnits(original) == 2,
            results);

        GameField copied(original);

        Unit* originalUnit = original.getUnitAt(1, 1);
        Unit* copiedUnit = copied.getUnitAt(1, 1);

        check("Copy contains independent unit objects",
            copied.getUnitsCount() == original.getUnitsCount() &&
            copiedUnit != nullptr &&
            copiedUnit != originalUnit,
            results);

        int copiedHealth = copiedUnit->getHealthValue();
        originalUnit->takeDamage(10, false, true);

        check("Changing original does not change copied unit",
            copiedUnit->getHealthValue() == copiedHealth,
            results);

        check("Terrain is copied",
            original.getTerrainAt(1, 1) != nullptr &&
            copied.getTerrainAt(1, 1) != nullptr &&
            original.getTerrainAt(1, 1)->getSymbol() ==
            copied.getTerrainAt(1, 1)->getSymbol(),
            results);

        GameField assigned(3, 3, 2);
        assigned = original;

        check("Copy assignment preserves units",
            assigned.getUnitsCount() == original.getUnitsCount() &&
            countUnits(assigned) == countUnits(original),
            results);

        GameField moved(std::move(assigned));

        check("Move constructor transfers units",
            moved.getUnitsCount() == 2 &&
            countUnits(moved) == 2,
            results);
        check("Moved-from field is left in an empty state",
            assigned.getUnitsCount() == 0 && assigned.isEmpty(), results);

        GameField moveAssigned(2, 2, 2);
        moveAssigned = std::move(moved);

        check("Move assignment transfers units",
            moveAssigned.getUnitsCount() == 2 &&
            countUnits(moveAssigned) == 2,
            results);
        check("Move-assigned-from field is left in an empty state",
            moved.getUnitsCount() == 0 && moved.isEmpty(), results);

        Unit* unitToKill = nullptr;

        if (moveAssigned.begin() != moveAssigned.end())
            unitToKill = *moveAssigned.begin();
        if (unitToKill != nullptr)
            unitToKill->takeDamage(100000, false, true);

        moveAssigned.removeDeadUnits();

        check("Iterator remains valid after dead unit removal",
            countUnits(moveAssigned) == 1 &&
            moveAssigned.getUnitsCount() == 1,
            results);

        printSummary(results);
    }
}

void runAllTests(const vector<UnitFactory*>& factories) {
    cout << "\n<<< RUNNING ALL TESTS >>>\n";

    testUnitFactories(factories);
    testTerrain();
    testNeutralObjects(factories);
    testStrategies(factories);
    testBaseObserver(factories);
    testRestrictions(factories);
    testCopyMoveIterators(factories);
    testBuildingFactory();
    testResourcesAndBuildings(factories);

    cout << "\nAll test groups finished.\n";
}

void runTestMenu(const vector<UnitFactory*>& factories) {
    while (true) {
        cout << "\n<<< TEST MENU >>>\n"
            << "1. Unit factories and unit cloning\n"
            << "2. Terrain and TerrainProxy\n"
            << "3. Neutral Objects\n"
            << "4. Movement Strategies\n"
            << "5. Base and Observer\n"
            << "6. Restrictions and Special Conditions\n"
            << "7. Copy, Move and Iterators\n"
            << "8. Building Factory and cloning\n"
            << "9. Player resources and buildings\n"
            << "10. Run All Tests\n"
            << "0. Back\n"
            << "\nChoice: ";

        int choice;
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Invalid input!\n";
            continue;
        }
        cin.ignore(10000, '\n');

        switch (choice) {
        case 1: testUnitFactories(factories); break;
        case 2: testTerrain(); break;
        case 3: testNeutralObjects(factories); break;
        case 4: testStrategies(factories); break;
        case 5: testBaseObserver(factories); break;
        case 6: testRestrictions(factories); break;
        case 7: testCopyMoveIterators(factories); break;
        case 8: testBuildingFactory(); break;
        case 9: testResourcesAndBuildings(factories); break;
        case 10: runAllTests(factories); break;
        case 0: return;
        default:
            cout << "Invalid choice!\n";
            break;
        }

        cout << "\nPress Enter to return to test menu...";
        cin.get();
    }
}
