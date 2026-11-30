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

        GameField moveAssigned(2, 2, 2);
        moveAssigned = std::move(moved);

        check("Move assignment transfers units",
            moveAssigned.getUnitsCount() == 2 &&
            countUnits(moveAssigned) == 2,
            results);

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

    testTerrain();
    testNeutralObjects(factories);
    testStrategies(factories);
    testBaseObserver(factories);
    testRestrictions(factories);
    testCopyMoveIterators(factories);

    cout << "\nAll test groups finished.\n";
}

void runTestMenu(const vector<UnitFactory*>& factories) {
    while (true) {
        cout << "\n<<< TEST MENU >>>\n"\
            << "1. Terrain and TerrainProxy\n"\
            << "2. Neutral Objects\n"\
            << "3. Movement Strategies\n"\
            << "4. Base and Observer\n"\
            << "5. Restrictions and Special Conditions\n"\
            << "6. Copy, Move and Iterators\n"\
            << "7. Run All Tests\n"\
            << "0. Back\n"\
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
        case 1: testTerrain(); break;
        case 2: testNeutralObjects(factories); break;
        case 3: testStrategies(factories); break;
        case 4: testBaseObserver(factories); break;
        case 5: testRestrictions(factories); break;
        case 6: testCopyMoveIterators(factories); break;
        case 7: runAllTests(factories); break;
        case 0: return;
        default:
            cout << "Invalid choice!\n";
            break;
        }

        cout << "\nPress Enter to return to test menu...";
        cin.get();
    }
}
