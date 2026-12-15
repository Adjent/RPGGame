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
#include "GameFacade.h"
#include "HelpHandler.h"
#include "MovementHandler.h"
#include "CombatHandler.h"
#include "EconomyHandler.h"
#include "InfoHandler.h"
#include "ServiceHandler.h"
#include "MoveCommand.h"
#include "StatusCommand.h"
#include "HealCommand.h"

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

        string message;
        check("Unresearched building cannot be constructed",
            !field.getMediator().buildPlayerBuilding(field, BuildingType::Hospital, message), results);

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
            !field.getMediator().buildPlayerBuilding(field, BuildingType::Hospital, message) &&
            base->getSwampResources() == swampBeforeFailedBuild &&
            base->getPlainsResources() == plainsBeforeFailedBuild, results);
        base->addSwampResource(2);
        base->addPlainsResource(2);
        bool built = field.getMediator().buildPlayerBuilding(field, BuildingType::Hospital, message);
        check("Researched Hospital can be built for 2+2 resources", built && base->getSwampResources() == 0 && base->getPlainsResources() == 0, results);
        check("Hospital increases current and maximum HP", built && rawUnit->getMaxHealthValue() == beforeMax + 10 && rawUnit->getHealthValue() == beforeHP + 10, results);
        Building* hospital = field.getBuildingAt(bx, by);
        check("An occupied building cell cannot be built on again",
            !field.getMediator().buildPlayerBuilding(field, BuildingType::Hospital, message), results);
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

        field.getMediator().resolveDeaths(field);

        check("Destroyed building is removed from the map",
            field.getBuildingAt(bx, by) == nullptr,
            results);

        check("Destroyed building cell becomes available",
            field.isCellAvailableForBuilding(bx, by),
            results);

        base->addPlainsResource(2);

        check("Weaponsmith research costs 2 plains resources",
            base->researchBuilding(BuildingType::Weaponsmith) &&
            base->getPlainsResources() == 0,
            results);

        base->addPlainsResource(5);

        int attackBeforeBuilding = rawUnit->getAttackValue();

        bool weaponBuilt = field.getMediator().buildPlayerBuilding(field, BuildingType::Weaponsmith, message);

        check("Weaponsmith construction costs 5 plains and gives +5 attack",
            weaponBuilt &&
            rawUnit->getAttackValue() == attackBeforeBuilding + 5 &&
            base->getPlainsResources() == 0,
            results);

        Building* weaponsmith = field.getBuildingAt(bx, by);

        if (weaponsmith)
            weaponsmith->takeDamage(200);

        field.getMediator().resolveDeaths(field);

        base->addSwampResource(5);

        int armorBeforeBuilding = rawUnit->getArmorValue();

        bool armorBuilt = field.getMediator().buildPlayerBuilding(field, BuildingType::Armorsmith, message);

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
        bool collected = field.getMediator().collectResource(field, rawUnit, collectMessage);
        check("Collected resource is immediately added to PlayerBase",
            collected && base->getPlainsResources() == plainsBeforeCollect + 1, results);
        bool collectedAgain = field.getMediator().collectResource(field, rawUnit, collectMessage);
        check("Resource collection on a cell is unlimited",
            collectedAgain && base->getPlainsResources() == plainsBeforeCollect + 2, results);
        auto nonPlayerUnit = factories[0]->create();
        int resourcesBeforeEnemyAttempt = base->getPlainsResources();
        check("Non-player unit cannot collect resources",
            !field.getMediator().collectResource(field, nonPlayerUnit.get(), collectMessage) &&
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

        bool unitCreated = field.getMediator().createUnit(
            field, base, factories[0], 1, 0
        );

        check("Mediator creates a unit through factory",
            unitCreated &&
            base->getUnit() != nullptr &&
            base->getCurrentUnitsCount() == 1,
            results);

        bool secondUnitCreated = field.getMediator().createUnit(
            field, base, factories[0], 2, 0
        );
        check("Mediator respects base unit capacity",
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

        field.getMediator().resolveDeaths(field);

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

        moveAssigned.getMediator().resolveDeaths(moveAssigned);

        check("Iterator remains valid after dead unit removal",
            countUnits(moveAssigned) == 1 &&
            moveAssigned.getUnitsCount() == 1,
            results);

        printSummary(results);
    }

    bool isFreeWalkableCell(const GameField& field, int x, int y) {
        if (x < 0 || x >= field.getWidth() || y < 0 || y >= field.getHeight()) return false;
        if (field.getBaseAt(x, y) != nullptr || field.getUnitAt(x, y) != nullptr) return false;
        Terrain* terrain = field.getTerrainAt(x, y);
        return terrain != nullptr && terrain->canEnter();
    }

    bool contains(const string& text, const string& part) {
        return text.find(part) != string::npos;
    }

    void testFacadeCommandsChain(const vector<UnitFactory*>& factories) {
        cout << "\n<<< FACADE, COMMANDS AND CHAIN OF RESPONSIBILITY >>>\n";
        TestResults results;
        if (factories.empty() || !factories[0]) { check("Factory available", false, results); printSummary(results); return; }

        GameField field(9, 9, 4);
        GameFacade facade(field);
        field.generateTerrain();

        auto playerBaseOwner = make_unique<PlayerBase>("Player", BaseColor::Red);
        PlayerBase* playerBase = playerBaseOwner.get();
        auto enemyBaseOwner = make_unique<Base>("Enemy 1", BaseColor::Blue);
        Base* enemyBase = enemyBaseOwner.get();
        auto enemyBase2Owner = make_unique<Base>("Enemy 2", BaseColor::Green);
        Base* enemyBase2 = enemyBase2Owner.get();
        field.addBase(std::move(playerBaseOwner), 0, 0);
        field.addBase(std::move(enemyBaseOwner), 8, 8);
        field.addBase(std::move(enemyBase2Owner), 8, 0);

        int px = -1, py = -1;
        vector<pair<int, int>> neighbours;
        const int dx[] = { 1, -1, 0, 0 };
        const int dy[] = { 0, 0, 1, -1 };
        for (int y = 0; y < field.getHeight() && px == -1; ++y)
            for (int x = 0; x < field.getWidth() && px == -1; ++x) {
                if (!isFreeWalkableCell(field, x, y) || field.getTerrainAt(x, y)->getSymbol() != '.') continue;
                vector<pair<int, int>> found;
                for (int i = 0; i < 4; ++i)
                    if (isFreeWalkableCell(field, x + dx[i], y + dy[i])) found.push_back({ x + dx[i], y + dy[i] });
                if (found.size() >= 2) { px = x; py = y; neighbours = found; }
            }
        if (px == -1) { check("Test layout found", false, results); printSummary(results); return; }

        check("Facade creates the player unit", facade.createUnit(playerBase, factories[0], px, py), results);
        Unit* player = facade.getPlayerUnit();
        check("Facade registers the player unit in the field", player != nullptr && playerBase->getUnit() == player, results);
        check("Facade refuses a second unit for a full base", !facade.createUnit(playerBase, factories[0], neighbours[1].first, neighbours[1].second), results);
        check("Facade creates an enemy unit next to the hero", facade.createUnit(enemyBase2, factories[0], neighbours[0].first, neighbours[0].second), results);
        Unit* enemy = enemyBase2->getUnit();

        string message;
        check("Facade refuses to produce a unit for a base that already has one", !facade.produceUnit(playerBase, factories[0], message) && !message.empty(), results);

        bool canProduce = false;
        for (int i = 0; i < 4; ++i)
            if (isFreeWalkableCell(field, 8 + dx[i], 8 + dy[i])) canProduce = true;
        bool produced = facade.produceUnit(enemyBase, factories[0], message);
        check("Facade produces a unit for an empty base when a cell is free", produced == canProduce, results);
        check("Produced unit stands next to its base",
            !produced || (enemyBase->getUnit() != nullptr &&
                abs(field.getX(enemyBase->getUnit()) - 8) + abs(field.getY(enemyBase->getUnit()) - 8) == 1), results);

        check("Facade reports a running game", facade.getGameState() == GameState::Running, results);
        string status = facade.getStatus();
        check("Status describes the hero, resources and game state",
            contains(status, "Hero: " + player->getType()) && contains(status, "Resources: swamp = 0, plains = 0") && contains(status, "Game state: running"), results);

        check("Research without resources fails and costs nothing", !facade.research(BuildingType::Weaponsmith, message) && !playerBase->isBuildingResearched(BuildingType::Weaponsmith), results);
        check("Distribute rejects negative and empty amounts", !facade.distributeResources(-1, 2, message) && !facade.distributeResources(0, 0, message), results);
        check("Distribute adds resources to the player base",
            facade.distributeResources(7, 3, message) && playerBase->getSwampResources() == 7 && playerBase->getPlainsResources() == 3, results);

        check("Facade researches Armorsmith for 2 swamp", facade.research(BuildingType::Armorsmith, message) && playerBase->getSwampResources() == 5, results);
        check("Facade refuses to research the same building twice", !facade.research(BuildingType::Armorsmith, message), results);
        int armorBefore = player->getArmorValue();
        check("Facade builds the researched Armorsmith on the hero's cell",
            facade.buildBuilding(BuildingType::Armorsmith, message) &&
            field.getBuildingAt(px, py) != nullptr && player->getArmorValue() == armorBefore + 5 && playerBase->getSwampResources() == 0, results);
        check("Facade refuses to build an unresearched building", !facade.buildBuilding(BuildingType::Hospital, message), results);

        int plainsBefore = playerBase->getPlainsResources();
        check("Facade collects a resource on plains", facade.collectResources(player, message) && playerBase->getPlainsResources() == plainsBefore + 1, results);

        int enemyHealthBefore = enemy->getHealthValue();
        check("Facade attacks a unit in range", facade.attack(player, enemy) && enemy->getHealthValue() <= enemyHealthBefore, results);
        check("Targets in range contain the enemy unit", !facade.getTargetsInRange(player).empty(), results);

        check("Facade moves the hero onto a free cell", facade.moveUnit(player, neighbours[1].first, neighbours[1].second).success, results);
        check("Facade refuses a move outside the field", !facade.moveUnit(player, -1, -1).success, results);
        field.relocateUnit(player, px, py);

        field.relocateUnit(player, 0, 0);
        player->takeDamage(player->getMaxHealthValue() * 6 / 10, false, true);
        check("Facade heals the hero standing on its base and starts a power surge", facade.heal(playerBase) > 0 && playerBase->isPowerSurgeActive(), results);
        check("A second heal during the same visit restores nothing", facade.heal(playerBase) == 0, results);
        field.relocateUnit(player, px, py);

        MoveCommand blockedMove(facade, player, -1, -1);
        check("MoveCommand reports a blocked move and uses no action", !blockedMove.execute() && blockedMove.getMessage() == "Movement blocked!", results);
        StatusCommand statusCommand(facade);
        check("StatusCommand returns the facade status and uses no action", !statusCommand.execute() && contains(statusCommand.getMessage(), "Hero:"), results);
        HealCommand healCommand(facade, playerBase);
        check("HealCommand reports that there is nothing to heal away from the base", !healCommand.execute() && healCommand.getMessage() == "Nothing to heal here", results);

        HelpHandler helpHandler;
        MovementHandler movementHandler(facade);
        CombatHandler combatHandler(facade);
        EconomyHandler economyHandler(facade);
        InfoHandler infoHandler(facade);
        ServiceHandler serviceHandler(facade, factories);
        check("setNext returns the linked handler", helpHandler.setNext(&movementHandler) == &movementHandler, results);
        movementHandler.setNext(&combatHandler)->setNext(&economyHandler)->setNext(&infoHandler)->setNext(&serviceHandler);

        HandleResult help = helpHandler.handle("help");
        check("Help handler answers 'help' with the commands of the whole chain",
            help.handled && !help.actionTaken && contains(help.message, "attack") && contains(help.message, "research") && contains(help.message, "status") && contains(help.message, "supply"), results);

        HandleResult unknown = helpHandler.handle("dance");
        check("An unknown command passes the whole chain and is reported",
            !unknown.handled && !unknown.actionTaken && contains(unknown.message, "Unknown command"), results);
        check("An empty command is not handled", !helpHandler.handle("   ").handled, results);

        HandleResult attackList = helpHandler.handle("attack");
        check("'attack' lists the targets without using an action", attackList.handled && !attackList.actionTaken, results);
        check("'attack 99' is rejected", helpHandler.handle("attack 99").handled && !helpHandler.handle("attack 99").actionTaken, results);
        HandleResult attackResult = helpHandler.handle("attack 1");
        check("'attack 1' is passed to the combat handler and uses an action", attackResult.handled && attackResult.actionTaken && contains(attackResult.message, "Attack"), results);

        string direction = neighbours[1].first > px ? "right" : neighbours[1].first < px ? "left" : neighbours[1].second > py ? "down" : "up";
        HandleResult moveResult = helpHandler.handle("  " + direction + "  ");
        check("A movement command is passed on to the movement handler (spaces ignored)", moveResult.handled && moveResult.actionTaken, results);
        check("The movement command moved the hero", field.getX(player) == neighbours[1].first && field.getY(player) == neighbours[1].second, results);
        HandleResult upperCase = helpHandler.handle("COLLECT");
        check("Commands are case-insensitive and reach the economy handler", upperCase.handled && upperCase.actionTaken && contains(upperCase.message, "Resources at base"), results);

        check("'research' without a building shows the usage", helpHandler.handle("research").handled && contains(helpHandler.handle("research").message, "Usage"), results);
        HandleResult research = helpHandler.handle("research weaponsmith");
        check("'research weaponsmith' is executed by a command through the chain", research.handled && research.actionTaken == playerBase->isBuildingResearched(BuildingType::Weaponsmith), results);
        HandleResult build = helpHandler.handle("build hospital");
        check("'build hospital' without research uses no action", build.handled && !build.actionTaken, results);

        HandleResult statusResult = helpHandler.handle("status");
        check("'status' is handled by the info handler", statusResult.handled && contains(statusResult.message, "Hero:"), results);
        HandleResult supply = helpHandler.handle("supply 2 2");
        check("The last handler of the chain receives 'supply'", supply.handled && !supply.actionTaken && contains(supply.message, "Distributed"), results);
        check("'supply' with wrong arguments shows the usage", contains(helpHandler.handle("supply x").message, "Usage"), results);
        check("'produce' with a wrong class number shows the usage", contains(helpHandler.handle("produce 99").message, "Usage"), results);
        check("'create' of a unit for a full base is reported", contains(helpHandler.handle("create 1 4 4").message, "could not"), results);

        HelpHandler shortHelp;
        MovementHandler shortMovement(facade);
        shortHelp.setNext(&shortMovement);
        HandleResult shortUnknown = shortHelp.handle("supply 1 1");
        check("A shorter chain reports commands it does not know", !shortUnknown.handled && contains(shortUnknown.message, "Unknown command"), results);
        check("A shorter chain help lists only its own commands", !contains(shortHelp.handle("help").message, "supply") && contains(shortHelp.handle("help").message, "up / down"), results);

        printSummary(results);
    }

    struct InteractiveWorld {
        GameField field;
        GameFacade facade;
        PlayerBase* playerBase = nullptr;
        Base* enemyBase = nullptr;
        Base* emptyBase = nullptr;
        Unit* player = nullptr;
        Unit* enemy = nullptr;
        int px = -1;
        int py = -1;
        vector<pair<int, int>> neighbours;
        HelpHandler help;
        MovementHandler movement;
        CombatHandler combat;
        EconomyHandler economy;
        InfoHandler info;
        ServiceHandler service;

        InteractiveWorld(const vector<UnitFactory*>& factories, bool withHero)
            : field(9, 9, 4), facade(field), movement(facade), combat(facade), economy(facade), info(facade), service(facade, factories) {
            field.generateTerrain();

            auto playerBaseOwner = make_unique<PlayerBase>("Player", BaseColor::Red);
            playerBase = playerBaseOwner.get();
            auto enemyBaseOwner = make_unique<Base>("Enemy 1", BaseColor::Green);
            enemyBase = enemyBaseOwner.get();
            auto emptyBaseOwner = make_unique<Base>("Enemy 2", BaseColor::Blue);
            emptyBase = emptyBaseOwner.get();
            field.addBase(std::move(playerBaseOwner), 0, 0);
            field.addBase(std::move(enemyBaseOwner), 8, 0);
            field.addBase(std::move(emptyBaseOwner), 8, 8);

            help.setNext(&movement)->setNext(&combat)->setNext(&economy)->setNext(&info)->setNext(&service);
            facade.setInputChain(&help);

            const int dx[] = { 1, -1, 0, 0 };
            const int dy[] = { 0, 0, 1, -1 };
            for (int y = 0; y < field.getHeight() && px == -1; ++y)
                for (int x = 0; x < field.getWidth() && px == -1; ++x) {
                    if (!isFreeWalkableCell(field, x, y) || field.getTerrainAt(x, y)->getSymbol() != '.') continue;
                    vector<pair<int, int>> found;
                    for (int i = 0; i < 4; ++i)
                        if (isFreeWalkableCell(field, x + dx[i], y + dy[i])) found.push_back({ x + dx[i], y + dy[i] });
                    if (found.size() >= 2) { px = x; py = y; neighbours = found; }
                }

            if (px == -1 || !withHero) return;

            facade.createUnit(playerBase, factories[0], px, py);
            player = facade.getPlayerUnit();
            facade.createUnit(enemyBase, factories[0], neighbours[0].first, neighbours[0].second);
            enemy = enemyBase->getUnit();
        }

        HandleResult input(const string& text) {
            string line = text;
            return facade.processInput(line);
        }
    };

    string directionTo(int fromX, int fromY, int toX, int toY) {
        return toX > fromX ? "right" : toX < fromX ? "left" : toY > fromY ? "down" : "up";
    }

    string snapshot(InteractiveWorld& w) {
        return to_string(w.field.getX(w.player)) + "," + to_string(w.field.getY(w.player)) + "," +
            to_string(w.player->getHealthValue()) + "," + to_string(w.player->getArmorValue()) + "," +
            to_string(w.enemy->getHealthValue()) + "," +
            to_string(w.playerBase->getSwampResources()) + "," + to_string(w.playerBase->getPlainsResources()) + "," +
            to_string(w.field.getUnitsCount()) + "," +
            (w.field.getBuildingAt(w.px, w.py) != nullptr ? "B" : "-") +
            (w.playerBase->isBuildingResearched(BuildingType::Hospital) ? "H" : "-") +
            (w.playerBase->isBuildingResearched(BuildingType::Weaponsmith) ? "W" : "-") +
            (w.playerBase->isBuildingResearched(BuildingType::Armorsmith) ? "A" : "-");
    }

    void testChainErrors(const vector<UnitFactory*>& factories) {
        cout << "\n<<< CHAIN: UNKNOWN COMMANDS AND BAD ARGUMENTS >>>\n";
        TestResults results;
        if (factories.empty() || !factories[0]) { check("Factory available", false, results); printSummary(results); return; }

        InteractiveWorld w(factories, true);
        if (w.px == -1) { check("Test layout found", false, results); printSummary(results); return; }

        GameField bareField(3, 3, 1);
        GameFacade bareFacade(bareField);
        string bareLine = "help";
        HandleResult noChain = bareFacade.processInput(bareLine);
        check("processInput without a chain reports it and does nothing", !noChain.handled && !noChain.actionTaken && contains(noChain.message, "not set"), results);
        HandleResult helpResult = w.input("help");
        check("processInput passes the string to the first handler of the chain", helpResult.handled && contains(helpResult.message, "attack") && contains(helpResult.message, "supply"), results);

        const string before = snapshot(w);

        const string unknownCommands[] = { "dance", "fly 3 4", "move unit 1 to 2,2", "??", "upp" };
        for (const string& command : unknownCommands) {
            HandleResult result = w.input(command);
            check("Unknown command '" + command + "' is reported and nothing changes",
                !result.handled && !result.actionTaken && contains(result.message, "Unknown command") && snapshot(w) == before, results);
        }
        HandleResult empty = w.input("   ");
        check("An empty command is not handled and nothing changes", !empty.handled && !empty.actionTaken && snapshot(w) == before, results);

        const string badArguments[] = {
            "up 5", "left right", "collect now", "heal me", "status 1", "units all", "buildings x", "help me",
            "research", "research castle", "research hospital now", "build", "build hospital at 3,3",
            "attack x", "attack 1 2", "attack 0", "attack 99",
            "supply x", "supply 1", "supply 1 2 3", "create 99 1 1", "create 1 a b", "create 1 1", "produce 0", "produce x"
        };
        for (const string& command : badArguments) {
            HandleResult result = w.input(command);
            check("Bad argument '" + command + "' gives 'Invalid argument' and changes nothing",
                result.handled && !result.actionTaken && contains(result.message, "Invalid argument") &&
                !contains(result.message, "Unknown command") && snapshot(w) == before, results);
        }

        printSummary(results);
    }

    void testRepeatedEventsAndMissingResources(const vector<UnitFactory*>& factories) {
        cout << "\n<<< REPEATED EVENTS, MISSING RESOURCES AND FREE POSITION >>>\n";
        TestResults results;
        if (factories.empty() || !factories[0]) { check("Factory available", false, results); printSummary(results); return; }

        InteractiveWorld w(factories, true);
        if (w.px == -1) { check("Test layout found", false, results); printSummary(results); return; }
        PlayerBase* base = w.playerBase;

        string before = snapshot(w);
        HandleResult research = w.input("research hospital");
        check("Research without resources is refused and costs nothing", research.handled && !research.actionTaken && !base->isBuildingResearched(BuildingType::Hospital) && snapshot(w) == before, results);
        HandleResult buildNotResearched = w.input("build armorsmith");
        check("Building something that is not researched is refused without side effects", buildNotResearched.handled && !buildNotResearched.actionTaken && snapshot(w) == before, results);

        w.input("supply 1 0");
        before = snapshot(w);
        HandleResult poorResearch = w.input("research armorsmith");
        check("Research with too few resources is refused and nothing is spent", !poorResearch.actionTaken && base->getSwampResources() == 1 && snapshot(w) == before, results);

        w.input("supply 6 0");
        check("Resources were distributed once", base->getSwampResources() == 7, results);
        HandleResult firstResearch = w.input("research armorsmith");
        check("The first research is accepted and pays 2 swamp", firstResearch.actionTaken && base->isBuildingResearched(BuildingType::Armorsmith) && base->getSwampResources() == 5, results);
        before = snapshot(w);
        HandleResult secondResearch = w.input("research armorsmith");
        check("The repeated research is refused and pays nothing", !secondResearch.actionTaken && snapshot(w) == before, results);

        int armorBefore = w.player->getArmorValue();
        HandleResult firstBuild = w.input("build armorsmith");
        check("The first build is accepted, pays 5 swamp and boosts armor by 5",
            firstBuild.actionTaken && w.field.getBuildingAt(w.px, w.py) != nullptr && base->getSwampResources() == 0 && w.player->getArmorValue() == armorBefore + 5, results);
        before = snapshot(w);
        HandleResult secondBuild = w.input("build armorsmith");
        check("The repeated build on the same cell is refused and does not boost again", !secondBuild.actionTaken && snapshot(w) == before, results);

        w.input("status");
        w.input("status");
        check("Showing the status does not boost the armor again", w.player->getArmorValue() == armorBefore + 5, results);

        w.player->takeDamage(w.player->getMaxHealthValue() * 6 / 10, false, true);
        w.field.relocateUnit(w.player, 0, 0);
        int damaged = w.player->getHealthValue();
        w.input("heal");
        int healed = w.player->getHealthValue();
        check("Healing at the base restores health but not above the maximum", healed > damaged && healed <= w.player->getMaxHealthValue(), results);
        w.input("heal");
        check("A repeated heal in the same visit restores nothing", w.player->getHealthValue() == healed, results);
        w.field.relocateUnit(w.player, w.px, w.py);

        before = snapshot(w);
        string towardsEnemy = directionTo(w.px, w.py, w.neighbours[0].first, w.neighbours[0].second);
        HandleResult occupiedMove = w.input(towardsEnemy);
        check("A move onto an occupied cell is rejected without side effects",
            occupiedMove.handled && !occupiedMove.actionTaken && contains(occupiedMove.message, "blocked") && snapshot(w) == before &&
            w.field.getUnitAt(w.px, w.py) == w.player && w.field.getUnitAt(w.neighbours[0].first, w.neighbours[0].second) == w.enemy, results);

        w.field.relocateUnit(w.player, 0, 0);
        before = snapshot(w);
        HandleResult outsideMove = w.input("up");
        check("A move outside the field is rejected without side effects", outsideMove.handled && !outsideMove.actionTaken && snapshot(w) == before, results);
        w.field.relocateUnit(w.player, w.px, w.py);

        int unitsBefore = w.field.getUnitsCount();
        check("Creating a unit on an occupied cell fails", !w.facade.createUnit(w.emptyBase, factories[0], w.px, w.py), results);
        check("The failed create did not occupy any limit", w.emptyBase->getCurrentUnitsCount() == 0 && w.field.getUnitsCount() == unitsBefore, results);
        HandleResult createFull = w.input("create 1 " + to_string(w.neighbours[1].first) + " " + to_string(w.neighbours[1].second));
        check("'create' for a base that already has a unit is refused without side effects", createFull.handled && !createFull.actionTaken && w.field.getUnitsCount() == unitsBefore, results);
        int enemyBaseUnits = w.enemyBase->getCurrentUnitsCount();
        int fieldUnits = w.field.getUnitsCount();
        w.enemy->takeDamage(100000, false, true);
        w.facade.resolveDeaths();
        w.facade.resolveDeaths();
        check("A dead unit frees the base limit exactly once", enemyBaseUnits == 1 && w.enemyBase->getCurrentUnitsCount() == 0 && w.field.getUnitsCount() == fieldUnits - 1, results);
        HandleResult noTarget = w.input("attack 1");
        check("Attacking after the target died is refused", noTarget.handled && !noTarget.actionTaken && contains(noTarget.message, "No targets"), results);

        int unitsNow = w.field.getUnitsCount();
        check("Creating a unit on a free cell works", w.facade.createUnit(w.emptyBase, factories[0], w.neighbours[1].first, w.neighbours[1].second) &&
            w.emptyBase->getCurrentUnitsCount() == 1 && w.field.getUnitsCount() == unitsNow + 1, results);

        printSummary(results);
    }

    void testInteractiveScenarios(const vector<UnitFactory*>& factories) {
        cout << "\n<<< INTERACTIVE SCENARIOS >>>\n";
        TestResults results;
        if (factories.empty() || !factories[0]) { check("Factory available", false, results); printSummary(results); return; }

        {
            InteractiveWorld w(factories, true);
            if (w.px == -1) { check("Test layout found", false, results); printSummary(results); return; }

            HandleResult units = w.input("units");
            check("Scenario 1: 'units' shows the units without using an action", units.handled && !units.actionTaken, results);
            HandleResult status = w.input("status");
            check("Scenario 1: 'status' shows the hero and the resources", contains(status.message, "Hero: " + w.player->getType()) && contains(status.message, "Resources: swamp = 0, plains = 0"), results);

            int enemyHealth = w.enemy->getHealthValue();
            HandleResult list = w.input("attack");
            check("Scenario 1: 'attack' lists the targets without using an action", list.handled && !list.actionTaken, results);
            HandleResult attack = w.input("attack 1");
            check("Scenario 1: 'attack 1' hits the enemy with the existing damage formula", attack.actionTaken && w.enemy->getHealthValue() <= enemyHealth, results);

            string direction = directionTo(w.px, w.py, w.neighbours[1].first, w.neighbours[1].second);
            HandleResult move = w.input(direction);
            check("Scenario 1: '" + direction + "' moves the hero onto the free cell",
                move.actionTaken && w.field.getX(w.player) == w.neighbours[1].first && w.field.getY(w.player) == w.neighbours[1].second, results);
        }

        {
            InteractiveWorld w(factories, true);
            if (w.px == -1) { check("Test layout found", false, results); printSummary(results); return; }
            PlayerBase* base = w.playerBase;

            w.input("supply 7 3");
            check("Scenario 2: 'supply 7 3' distributes the resources to the base", base->getSwampResources() == 7 && base->getPlainsResources() == 3, results);
            HandleResult research = w.input("research armorsmith");
            check("Scenario 2: 'research armorsmith' pays 2 swamp", research.actionTaken && base->getSwampResources() == 5 && base->isBuildingResearched(BuildingType::Armorsmith), results);
            int armorBefore = w.player->getArmorValue();
            HandleResult build = w.input("build armorsmith");
            check("Scenario 2: 'build armorsmith' builds on the hero's cell and boosts the armor",
                build.actionTaken && w.field.getBuildingAt(w.px, w.py) != nullptr && w.player->getArmorValue() == armorBefore + 5 && base->getSwampResources() == 0, results);
            HandleResult collect = w.input("collect");
            check("Scenario 2: 'collect' adds a plains resource", collect.actionTaken && base->getPlainsResources() == 4, results);
            HandleResult buildings = w.input("buildings");
            check("Scenario 2: 'buildings' shows the buildings without using an action", buildings.handled && !buildings.actionTaken, results);
            check("Scenario 2: 'status' shows the final resources", contains(w.input("status").message, "swamp = 0, plains = 4"), results);
        }

        {
            InteractiveWorld w(factories, false);
            if (w.px == -1) { check("Test layout found", false, results); printSummary(results); return; }
            PlayerBase* base = w.playerBase;

            bool canProduce = false;
            const int dx[] = { 1, -1, 0, 0 };
            const int dy[] = { 0, 0, 1, -1 };
            for (int i = 0; i < 4; ++i)
                if (isFreeWalkableCell(w.field, dx[i], dy[i])) canProduce = true;

            HandleResult produce = w.input("produce 1");
            bool produced = base->getUnit() != nullptr;
            check("Scenario 3: 'produce 1' produces a unit next to the base when a cell is free", produce.handled && !produce.actionTaken && produced == canProduce, results);

            if (produced) {
                Unit* hero = w.facade.getPlayerUnit();
                check("Scenario 3: the produced unit is the hero and stands next to the base", hero == base->getUnit() && w.field.getX(hero) + w.field.getY(hero) == 1, results);

                int unitsBefore = w.field.getUnitsCount();
                HandleResult second = w.input("produce 1");
                check("Scenario 3: a second 'produce 1' is refused without side effects", second.handled && w.field.getUnitsCount() == unitsBefore && base->getCurrentUnitsCount() == 1, results);

                hero->takeDamage(hero->getMaxHealthValue() * 6 / 10, false, true);
                w.field.relocateUnit(hero, 0, 0);
                int damaged = hero->getHealthValue();
                w.input("heal");
                check("Scenario 3: 'heal' at the base restores health up to the maximum at most", hero->getHealthValue() > damaged && hero->getHealthValue() <= hero->getMaxHealthValue(), results);
                int healed = hero->getHealthValue();
                w.input("heal");
                check("Scenario 3: a second 'heal' in the same visit restores nothing", hero->getHealthValue() == healed, results);
            }
        }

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
    testFacadeCommandsChain(factories);
    testChainErrors(factories);
    testRepeatedEventsAndMissingResources(factories);
    testInteractiveScenarios(factories);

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
            << "11. Facade, Commands and Chain of Responsibility\n"
            << "12. Chain: unknown commands and bad arguments\n"
            << "13. Repeated events, missing resources and free position\n"
            << "14. Interactive scenarios\n"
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
        case 11: testFacadeCommandsChain(factories); break;
        case 12: testChainErrors(factories); break;
        case 13: testRepeatedEventsAndMissingResources(factories); break;
        case 14: testInteractiveScenarios(factories); break;
        case 0: return;
        default:
            cout << "Invalid choice!\n";
            break;
        }

        cout << "\nPress Enter to return to test menu...";
        cin.get();
    }
}
