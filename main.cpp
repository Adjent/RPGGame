#include <iostream>
#include <windows.h>
#include <limits>
#include <string>
#include <vector>
#include <ctime>
#include <memory>
#include <utility>
#include <cstdlib>

#include "GameField.h"
#include "HammerFactory.h"
#include "MaceFactory.h"
#include "SwordFactory.h"
#include "AxeFactory.h"
#include "ArcherFactory.h"
#include "MageFactory.h"
#include "ActionResult.h"
#include "MovementStrategy.h"
#include "AggressiveStrategy.h"
#include "DefensiveStrategy.h"
#include "PowerSurgeStrategy.h"
#include "Tests.h"
#include "PlayerBase.h"
#include "Building.h"

using namespace std;

void clearScreen() {
    system("cls");
}

int getValidInput(int min, int max) {
    int value;

    while (true) {
        cin >> value;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');

            cout << "Invalid input! Enter a number ("
                << min << "-" << max << "): ";
        }
        else if (value < min || value > max) {
            cout << "Invalid choice! Enter a number ("
                << min << "-" << max << "): ";

            cin.ignore(10000, '\n');
        }
        else {
            cin.ignore(10000, '\n');
            return value;
        }
    }
}

bool isInHealingZone(Unit* unit, GameField& field, int baseX, int baseY) {
    int x = field.getX(unit);
    int y = field.getY(unit);

    return x == baseX && y == baseY;
}

int healAtBase(
    Unit* unit,
    int& healsUsed,
    bool& healedThisVisit
) {
    if (unit == nullptr || unit->isDead())
        return 0;

    if (healsUsed >= 3 || healedThisVisit)
        return 0;

    if (unit->getHealthValue() * 2 >= unit->getMaxHealthValue())
        return 0;

    int lostHealth =
        unit->getMaxHealthValue() - unit->getHealthValue();

    int healAmount = lostHealth / 2;

    if (healAmount <= 0)
        return 0;

    int restored = unit->heal(healAmount);

    if (restored > 0) {
        healsUsed++;
        healedThisVisit = true;
    }

    return restored;
}

void startGame(
    const vector<UnitFactory*>& factories,
    const int fieldW,
    const int fieldH,
    const int unitCnt
) {
    if (fieldW < 3 || fieldH < 3 || factories.empty()) {
        cout << "Invalid game settings!\n";
        cin.get();
        return;
    }

    GameField field(fieldW, fieldH, unitCnt);

    const int baseX[] = {
        0, fieldW - 1, fieldW - 1, 0
    };

    const int baseY[] = {
        0, fieldH - 1, 0, fieldH - 1
    };

    const int unitX[] = {
        1, fieldW - 2, fieldW - 2, 1
    };

    const int unitY[] = {
        0, fieldH - 1, 0, fieldH - 1
    };

    const BaseColor colors[] = {
        BaseColor::Red,
        BaseColor::Blue,
        BaseColor::Green,
        BaseColor::Yellow
    };

    const string baseNames[] = {
        "Player",
        "Enemy 1",
        "Enemy 2",
        "Enemy 3"
    };

    clearScreen();

    cout << "<<< WELCOME TO THE GAME >>>\n\n"
        << "1. Hammerman\n"
        << "2. Maceman\n"
        << "3. Swordman\n"
        << "4. Viking\n"
        << "5. Archer\n"
        << "6. Wizard\n"
        << "0. Exit game\n\n"
        << "Select class (0-6): ";

    int classChoice = getValidInput(0, 6);

    if (classChoice == 0)
        return;

    cout << "\nEnter the number of enemies (1-3): ";

    int enemiesCount = getValidInput(1, 3);

    if (enemiesCount + 1 > unitCnt) {
        cout << "Not enough unit slots!\n";
        cin.get();
        return;
    }

    vector<int> enemyFactories;

    for (int i = 0; i < enemiesCount; ++i) {
        enemyFactories.push_back(
            rand() % static_cast<int>(factories.size())
        );
    }

    // Create player base.
    auto playerBase = make_unique<PlayerBase>(
        baseNames[0],
        colors[0]
    );

    if (!field.addBase(
        std::move(playerBase),
        baseX[0],
        baseY[0]
    )) {
        cout << "Failed to create player base!\n";
        cin.get();
        return;
    }

    PlayerBase* playerBasePtr = field.getPlayerBase();

    // Create player unit.
    if (!playerBasePtr->createUnit(
        factories[classChoice - 1],
        field,
        unitX[0],
        unitY[0]
    )) {
        cout << "Failed to create player unit!\n";
        cin.get();
        return;
    }

    Unit* player = playerBasePtr->getUnit();

    field.setPlayerUnit(player);

    // Create enemy bases and units.
    vector<Base*> enemyBases;

    for (int i = 0; i < enemiesCount; ++i) {
        int corner = i + 1;

        auto enemyBase = make_unique<Base>(
            baseNames[corner],
            colors[corner]
        );

        if (!field.addBase(
            std::move(enemyBase),
            baseX[corner],
            baseY[corner]
        )) {
            cout << "Failed to create enemy base!\n";
            cin.get();
            return;
        }

        Base* enemyBasePtr = field.getBaseAt(
            baseX[corner],
            baseY[corner]
        );

        enemyBases.push_back(enemyBasePtr);

        if (!enemyBasePtr->createUnit(
            factories[enemyFactories[i]],
            field,
            unitX[corner],
            unitY[corner]
        )) {
            cout << "Failed to create enemy unit!\n";
            cin.get();
            return;
        }
    }

    int playerHealsUsed = 0;
    bool playerHealedThisVisit = false;
    int playerPowerSurgeTurns = 0;

    vector<int> enemyHealsUsed(enemiesCount, 0);
    vector<bool> enemyHealedThisVisit(enemiesCount, false);
    vector<int> enemyPowerSurgeTurns(enemiesCount, 0);

    AggressiveStrategy aggressiveStrategy;
    DefensiveStrategy defensiveStrategy;
    PowerSurgeStrategy powerSurgeStrategy;

    cout << "\nAll bases and units have been created!\n";
    cout << "Press Enter to start...";
    cin.get();

    field.generateTerrain();
    field.generateNeutralObjects();
    field.generateEnemyBuildings(enemyBases);

    // Game cycle.
    while (true) {

        if (playerBasePtr->isDestroyed()) {
            clearScreen();

            cout << "<<< GAME OVER >>>\n"
                << "Your base has been destroyed!\n";

            break;
        }

        bool enemiesAlive = false;

        for (Base* enemyBase : enemyBases) {
            if (!enemyBase->isDestroyed()) {
                enemiesAlive = true;
                break;
            }
        }

        if (!enemiesAlive) {
            clearScreen();

            cout << "<<< VICTORY >>>\n"
                << "All enemy bases have been destroyed!\n";

            break;
        }

        // Player turn.
        if (isInHealingZone(
            player,
            field,
            field.getBaseX(playerBasePtr),
            field.getBaseY(playerBasePtr)
        )) {
            int restored = healAtBase(
                player,
                playerHealsUsed,
                playerHealedThisVisit
            );

            if (restored > 0) {
                playerPowerSurgeTurns = 3;

                cout << "\nYou healed at your base!\n"
                    << "Restored HP: " << restored << "\n"
                    << "POWER SURGE ACTIVATED!\n"
                    << "You will have 2 actions per turn for 3 turns.\n"
                    << "\nPress Enter...";
                cin.get();
            }
        }
        else {
            playerHealedThisVisit = false;
        }

        bool playerSurgeActive = playerPowerSurgeTurns > 0;
        int playerActionsPerTurn = playerSurgeActive ? 2 : 1;

        int playerActionsUsed = 0;
        bool exitRequested = false;

        while (playerActionsUsed < playerActionsPerTurn) {

            clearScreen();

            cout << "<<< YOUR TURN >>>\n"
                << "Your hero: " << player->getType() << "\n"
                << "Resources: Swamp = " << playerBasePtr->getSwampResources()
                << ", Plains = " << playerBasePtr->getPlainsResources() << "\n";
            if (playerSurgeActive) {
                cout << "\n<<< POWER SURGE >>>\n"
                    << "Turns remaining: " << playerPowerSurgeTurns << "\n"
                    << "Actions: " << playerActionsUsed + 1
                    << "/" << playerActionsPerTurn << "\n";
            }

            field.printField();

            cout << "\n1. Up"
                << "\n2. Down"
                << "\n3. Left"
                << "\n4. Right"
                << "\n5. Attack in radius"
                << "\n6. Show all units info"
                << "\n7. Collect resource on current cell"
                << "\n8. Research building"
                << "\n9. Build building"
                << "\n10. Show buildings info"
                << "\n0. Exit game"
                << "\n\nChoice: ";

            int choice = getValidInput(0, 10);

            if (choice == 0) {
                exitRequested = true;
                break;
            }

            int px = field.getX(player);
            int py = field.getY(player);
            int nx = px;
            int ny = py;
            bool actionTaken = true;

            switch (choice) {
            case 1:
                ny--;
                break;

            case 2:
                ny++;
                break;

            case 3:
                nx--;
                break;

            case 4:
                nx++;
                break;

            case 5: {
                struct AttackTarget {
                    Unit* unit;
                    Building* building;
                };
                vector<AttackTarget> targets;

                //units in range
                for (Unit* u : field) {
                    if (u != player && !u->isDead()) {
                        int distance = abs(px - field.getX(u)) + abs(py - field.getY(u));
                        if (distance <= player->getRange()) {
                            targets.push_back({ u, nullptr });
                        }
                    }
                }

                //buildings in range
                for (const auto& building : field.getBuildings()) {
                    if (building->isDestroyed() || !building->getOwnerBase() || building->getOwnerBase()->isPlayerControlled()) {
                        continue;
                    }
                    int distance = abs(px - field.getX(building.get())) + abs(py - field.getY(building.get()));
                    if (distance <= player->getRange()) {
                        targets.push_back({ nullptr, building.get() });
                    }
                }

                if (targets.empty()) {
                    cout << "\nNo targets in range!\n"
                        << "Press Enter...";
                    cin.get();

                    actionTaken = false;
                }
                else {
                    cout << "\nTargets in range:\n";
                    for (size_t i = 0; i < targets.size(); ++i) {
                        cout << i + 1 << ". ";

                        if (targets[i].unit != nullptr) {
                            cout << "Unit: ";
                            targets[i].unit->printInfo();
                        }
                        else {
                            cout << "Building type "
                                << buildingTypeToString(targets[i].building->getType())
                                << " at ("
                                << field.getX(targets[i].building) << ", "
                                << field.getY(targets[i].building) << ")\n";
                        }
                    }

                    cout << "\nSelect target (1-" << targets.size() << "): ";
                    int targetChoice = getValidInput(1, static_cast<int>(targets.size()));
                    AttackTarget target = targets[targetChoice - 1];

                    if (target.unit != nullptr) {
                        player->attackTarget(target.unit, &field);
                    }
                    else {
                        player->attackBuilding(target.building, &field);
                    }

                    cout << "\nAttack completed!\n" << "Press Enter...";
                    cin.get();
                }

                break;
            }

            case 6: {
                clearScreen();
                field.printField();
                cout << "\n";
                field.printAllUnitsInfo();
                cout << "\nPress Enter to return...";
                cin.get();

                actionTaken = false;
                break;
            }

            case 7: {
                string message;
                bool success = field.collectResource(player, message);
                cout << "\n" << message << "\n"
                    << "Resources at base: swamp = "
                    << playerBasePtr->getSwampResources()
                    << ", plains = "
                    << playerBasePtr->getPlainsResources()
                    << "\nPress Enter...";
                cin.get();
                if (!success)actionTaken = false;
                break;
            }

            case 8: {
                bool success = false;
                cout << "\nResearch:\n"
                    << "1. Armorsmith - 2 swamp resources "
                    << (playerBasePtr->isBuildingResearched(BuildingType::Armorsmith)
                        ? "[researched]" : "") << "\n"
                    << "2. Weaponsmith - 2 plains resources "
                    << (playerBasePtr->isBuildingResearched(BuildingType::Weaponsmith)
                        ? "[researched]" : "") << "\n"
                    << "3. Hospital - 1 swamp + 1 plains resource "
                    << (playerBasePtr->isBuildingResearched(BuildingType::Hospital)
                        ? "[researched]" : "") << "\n"
                    << "Choice: ";

                int typeChoice = getValidInput(1, 3);
                BuildingType type = typeChoice == 1 ? BuildingType::Armorsmith : typeChoice == 2 ? BuildingType::Weaponsmith : BuildingType::Hospital;
                string message;
                if (playerBasePtr->researchBuilding(type)) {
                    message = "Research completed! You can now construct this building.";
                    success = true;
                }
                else if (playerBasePtr->isBuildingResearched(type)) {
                    message = "This building has already been researched.";
                    success = false;
                }
                else {
                    message = "Not enough resources for this research.";
                    success = false;
                }

                cout << "\n" << message << "\nPress Enter...";
                cin.get();
                if (!success)actionTaken = false;
                break;
            }

            case 9: {
                cout << "\nAvailable buildings:\n"
                    << "1. Hospital - 2 plains + 2 swamp\n"
                    << "2. Weaponsmith - 5 plains\n"
                    << "3. Armorsmith - 5 swamp\n"
                    << "Choose building (1-3): ";

                int typeChoice = getValidInput(1, 3);
                BuildingType type = typeChoice == 1 ? BuildingType::Hospital : typeChoice == 2 ? BuildingType::Weaponsmith : BuildingType::Armorsmith;
                int bx = field.getX(player);
                int by = field.getY(player);
                string message;
                bool success = field.buildPlayerBuilding(type, bx, by, message);

                cout << "\n" << message << "\nPress Enter...";
                cin.get();

                if (!success)actionTaken = false;
                break;
            }

            case 10: {
                clearScreen();
                field.printBuildingsInfo();

                cout << "\nPress Enter to return...";
                cin.get();

                actionTaken = false;
                break;
            }

            } // End switch.

            if (choice >= 1 && choice <= 4) {
                if (!player->move(&field, nx, ny)) {
                    cout << "\nMovement blocked!\n";
                    cin.get();
                    actionTaken = false;
                }
                else {
                    string message = field.getLastInteractionMessage();

                    if (!message.empty()) {
                        cout << "\n" << message << "\n";
                        cout << "Press Enter...";
                        cin.get();
                    }
                }
            }

            if (!actionTaken)continue;
            field.removeDeadUnits();
            field.removeDestroyedBuildings();

            ++playerActionsUsed;

            if (isInHealingZone(
                player,
                field,
                field.getBaseX(playerBasePtr),
                field.getBaseY(playerBasePtr)
            )) {
                int restored = healAtBase(
                    player,
                    playerHealsUsed,
                    playerHealedThisVisit
                );

                if (restored > 0) {
                    playerPowerSurgeTurns = 3;

                    cout << "\nYou healed at your base!\n"
                        << "Restored HP: " << restored << "\n"
                        << "POWER SURGE ACTIVATED!\n"
                        << "It will be available from your next turn.\n"
                        << "\nPress Enter...";
                    cin.get();
                }
            }
            else {
                playerHealedThisVisit = false;
            }
        }

        if (exitRequested) {
            cout << "\nExit the game.\n";
            break;
        }

        if (playerSurgeActive && playerPowerSurgeTurns > 0) {
            --playerPowerSurgeTurns;
        }

        if (playerBasePtr->isDestroyed())
            continue;

        // Enemy turn.
        vector<string> enemyLogs;

        for (int i = 0; i < enemiesCount; ++i) {
            Base* enemyBase = enemyBases[i];

            if (enemyBase->isDestroyed())continue;
            Unit* enemy = enemyBase->getUnit();
            if (enemy == nullptr || enemy->isDead())continue;

            int enemyBaseX = field.getBaseX(enemyBase);
            int enemyBaseY = field.getBaseY(enemyBase);

            string enemyName = enemy->getType() + "#" + to_string(enemy->getId());

            if (isInHealingZone(enemy, field, enemyBaseX, enemyBaseY)) {
                bool healedThisVisit = enemyHealedThisVisit[i];

                int restored = healAtBase(
                    enemy,
                    enemyHealsUsed[i],
                    healedThisVisit
                );

                enemyHealedThisVisit[i] = healedThisVisit;

                if (restored > 0) {
                    enemyPowerSurgeTurns[i] = 3;

                    enemyLogs.push_back(enemyName + " heals at base! (Restored HP: " + to_string(restored) + ")");
                }
            }
            else {
                enemyHealedThisVisit[i] = false;
            }

            MovementStrategy* strategy = nullptr;

            bool surgeActive = enemyPowerSurgeTurns[i] > 0;

            int actionsPerTurn = 1;

            if (surgeActive) {
                strategy = &powerSurgeStrategy;
                actionsPerTurn = 2;
            }
            else if (enemy->getHealthValue() * 2 < enemy->getMaxHealthValue() && enemyHealsUsed[i] < 3) {
                strategy = &defensiveStrategy;
            }
            else {
                strategy = &aggressiveStrategy;
            }

            // Execute enemy actions.
            for (int action = 0; action < actionsPerTurn; ++action) {

                if (player->isDead())
                    break;

                ActionResult result = strategy->execute(
                    enemy,
                    player,
                    &field,
                    enemyBaseX,
                    enemyBaseY
                );

                string interactionMessage =
                    field.getLastInteractionMessage();

                if (!interactionMessage.empty()) {
                    enemyLogs.push_back(enemyName + ": " + interactionMessage);
                    field.clearLastInteractionMessage();
                }

                // Build combat log.
                switch (result.type) {

                case ActionType::Attack:
                    enemyLogs.push_back(
                        enemyName + " attacks you! (Your HP: "
                        + to_string(player->getHealthValue())
                        + ", Armor: "
                        + to_string(player->getArmorValue()) + ")"
                    );
                    break;

                case ActionType::Move: {
                    string logMsg = enemyName + " moves " + result.direction;
                    if (result.success)
                        enemyLogs.push_back(logMsg + " (Success)");
                    else
                        enemyLogs.push_back(logMsg + " (Blocked)");
                    break;
                }

                case ActionType::Wait:
                    if (surgeActive && !result.success) {
                        enemyLogs.push_back(enemyName + " does not attack during Power Surge.");
                    }
                    else {
                        enemyLogs.push_back(enemyName + " stays near the base.");
                    }
                    break;
                }

                if (isInHealingZone(
                    enemy,
                    field,
                    enemyBaseX,
                    enemyBaseY
                )) {
                    bool healedThisVisit = enemyHealedThisVisit[i];
                    int restored = healAtBase(
                        enemy,
                        enemyHealsUsed[i],
                        healedThisVisit
                    );

                    enemyHealedThisVisit[i] = healedThisVisit;

                    if (restored > 0) {
                        enemyPowerSurgeTurns[i] = 3;
                        enemyLogs.push_back(enemyName + " heals at base! (Restored HP: " + to_string(restored) + ")");
                    }
                }
                else {
                    enemyHealedThisVisit[i] = false;
                }
            }

            if (surgeActive && enemyPowerSurgeTurns[i] > 0) {
                --enemyPowerSurgeTurns[i];
            }

            if (player->isDead())
                break;
        }

        field.removeDeadUnits();
        field.removeDestroyedBuildings();
        // Enemy turn log.
        clearScreen();

        cout << "<<< ENEMY TURN RESULT >>>\n\n";

        field.printField();

        cout << "\nCombat log:\n";

        for (const string& log : enemyLogs) {
            cout << log << "\n";
        }

        cout << "\nPress Enter to continue...";
        cin.get();

    } // End game cycle.

    cout << "\nPress Enter to return to menu...";
    cin.get();
}

int main() {
    setlocale(LC_ALL, "Russian");
    srand(static_cast<unsigned int>(time(0)));

    const int fieldW = 21;
    const int fieldH = 21;
    const int unitCnt = 10;

    HammerFactory f1;
    MaceFactory f2;
    SwordFactory f3;
    AxeFactory f4;
    ArcherFactory f5;
    MageFactory f6;

    vector<UnitFactory*> factories = {
        &f1,
        &f2,
        &f3,
        &f4,
        &f5,
        &f6
    };

    while (true) {
        clearScreen();

        cout << "<<< WELCOME >>>\n\n"
            << "1. Start game\n"
            << "2. Test menu\n"
            << "0. Exit\n"
            << "\nChoice: ";

        int choice = getValidInput(0, 2);

        switch (choice) {

        case 1:
            startGame(
                factories,
                fieldW,
                fieldH,
                unitCnt
            );
            break;

        case 2:
            runTestMenu(factories);
            break;

        case 0:
            return 0;
        }
    }

    return 0;
}
