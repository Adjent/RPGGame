#include <iostream>
#include <windows.h>
#include <limits>
#include <string>
#include <vector>
#include <ctime>
#include <memory>
#include <utility>
#include <cstdlib>
#include <cctype>

#include "ActionResult.h"
#include "AggressiveStrategy.h"
#include "ArcherFactory.h"
#include "AxeFactory.h"
#include "Building.h"
#include "CombatHandler.h"
#include "DefensiveStrategy.h"
#include "EconomyHandler.h"
#include "GameFacade.h"
#include "GameField.h"
#include "HammerFactory.h"
#include "HelpHandler.h"
#include "InfoHandler.h"
#include "LoadHandler.h"
#include "LogHandler.h"
#include "MaceFactory.h"
#include "MageFactory.h"
#include "MovementHandler.h"
#include "MovementStrategy.h"
#include "PlayerBase.h"
#include "PowerSurgeStrategy.h"
#include "SaveHandler.h"
#include "ServiceHandler.h"
#include "StrategySelector.h"
#include "SwordFactory.h"
#include "Tests.h"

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
            cout << "Invalid input! Enter a number (" << min << "-" << max << "): ";
        }
        else if (value < min || value > max) {
            cout << "Invalid choice! Enter a number (" << min << "-" << max << "): ";
            cin.ignore(10000, '\n');
        }
        else {
            cin.ignore(10000, '\n');
            return value;
        }
    }
}

string readCommand() {
    static const string menuCommands[] = {
        "exit", "up", "down", "left", "right", "attack",
        "units", "collect", "research", "build", "buildings",
        "save", "load"
    };

    string line;
    if (!getline(cin, line)) return "exit";
    size_t first = line.find_first_not_of(" \t\r");
    if (first == string::npos) return "";
    size_t last = line.find_last_not_of(" \t\r");

    line = line.substr(first, last - first + 1);

    bool isNumber = line.size() <= 2;

    for (char symbol : line) {
        if (!isdigit(static_cast<unsigned char>(symbol))) {
            isNumber = false;
        }
    }
    if (isNumber && stoi(line) <= 12) return menuCommands[stoi(line)];
    return line;
}

string chooseAttackCommand(GameFacade& facade, Unit* player) {
    vector<AttackTarget> targets = facade.getTargetsInRange(player);

    if (targets.empty()) return "attack";

    facade.printTargets(targets);

    cout << "\nSelect target (1-" << targets.size() << "): ";
    int targetChoice = getValidInput(1, static_cast<int>(targets.size()));

    return "attack " + to_string(targetChoice);
}

string chooseResearchCommand(PlayerBase* playerBase) {
    static const string names[] = { "armorsmith", "weaponsmith", "hospital" };

    cout << "\nResearch:\n"
        << "1. Armorsmith - 2 swamp resources " << (playerBase->isBuildingResearched(BuildingType::Armorsmith) ? "[researched]" : "") << "\n"
        << "2. Weaponsmith - 2 plains resources " << (playerBase->isBuildingResearched(BuildingType::Weaponsmith) ? "[researched]" : "") << "\n"
        << "3. Hospital - 1 swamp + 1 plains resource " << (playerBase->isBuildingResearched(BuildingType::Hospital) ? "[researched]" : "") << "\n"
        << "Choice: ";

    int typeChoice = getValidInput(1, 3);
    return "research " + names[typeChoice - 1];
}

string chooseBuildCommand() {
    static const string names[] = { "hospital", "weaponsmith", "armorsmith" };

    cout << "\nAvailable buildings:\n"
        << "1. Hospital - 2 plains + 2 swamp\n"
        << "2. Weaponsmith - 5 plains\n"
        << "3. Armorsmith - 5 swamp\n"
        << "Choose building (1-3): ";

    int typeChoice = getValidInput(1, 3);

    return "build " + names[typeChoice - 1];
}

string chooseFileCommand(const string& action) {
    const string defaultName = "savegame.sav";
    cout << "\nFile name (Enter for " << defaultName << "): ";

    string name;
    getline(cin, name);
    size_t first = name.find_first_not_of(" \t\r");
    if (first == string::npos) return action + " " + defaultName;
    size_t last = name.find_last_not_of(" \t\r");

    return action + " " + name.substr(first, last - first + 1);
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
    const string defaultLogFile = "game_log";
    auto logger = make_shared<LoggingProxy>();
    string logMessage;

    if (!logger->setLoggerFromString("file", defaultLogFile, logMessage)) {
        cout << "Warning: logging is off. " << logMessage << "\n";
    }
    else {
        logger->record(LogLevel::Info, "GAME", "New game started");
    }
    GameFacade facade(field, logger);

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

    if (classChoice == 0) return;

    cout << "\nEnter the number of enemies (1-3): ";

    int enemiesCount = getValidInput(1, 3);

    if (enemiesCount + 1 > unitCnt) {
        cout << "Not enough unit slots!\n";
        cin.get();
        return;
    }

    vector<int> enemyFactories;

    for (int i = 0; i < enemiesCount; ++i) enemyFactories.push_back(rand() % static_cast<int>(factories.size()));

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
    if (!facade.createUnit(
        playerBasePtr,
        factories[classChoice - 1],
        unitX[0],
        unitY[0]
    )) {
        cout << "Failed to create player unit!\n";
        cin.get();
        return;
    }

    Unit* player = playerBasePtr->getUnit();

    // Create enemy bases and units.
    vector<Base*> enemyBases;

    for (int i = 0; i < enemiesCount; ++i) {
        int corner = i + 1;

        auto enemyBase = make_unique<Base>(baseNames[corner], colors[corner]);

        if (!field.addBase(
            std::move(enemyBase),
            baseX[corner],
            baseY[corner]
        )) {
            cout << "Failed to create enemy base!\n";
            cin.get();
            return;
        }

        Base* enemyBasePtr = field.getBaseAt(baseX[corner], baseY[corner]);

        enemyBases.push_back(enemyBasePtr);

        if (!facade.createUnit(
            enemyBasePtr,
            factories[enemyFactories[i]],
            unitX[corner],
            unitY[corner]
        )) {
            cout << "Failed to create enemy unit!\n";
            cin.get();
            return;
        }
        enemyBasePtr->getUnit()->setCurrentOrder(UnitOrder::Aggressive);
    }

    AggressiveStrategy aggressiveStrategy;
    DefensiveStrategy defensiveStrategy;
    PowerSurgeStrategy powerSurgeStrategy;

    HelpHandler helpHandler;
    MovementHandler movementHandler(facade);
    CombatHandler combatHandler(facade);
    EconomyHandler economyHandler(facade);
    InfoHandler infoHandler(facade);
    ServiceHandler serviceHandler(facade, factories);
    LogHandler logHandler(facade);
    SaveHandler saveHandler(facade);
    LoadHandler loadHandler(facade);

    helpHandler.setNext(&movementHandler)->setNext(&combatHandler)->setNext(&economyHandler)->setNext(&infoHandler)->setNext(&logHandler)->setNext(&saveHandler)->setNext(&loadHandler);
    facade.setInputChain(&helpHandler);
    const bool serviceCommands = false;

    if (serviceCommands)loadHandler.setNext(&serviceHandler);

    cout << "\nAll bases and units have been created!\n";
    cout << "Press Enter to start...";
    cin.get();

    field.generateTerrain();
    field.generateNeutralObjects();
    facade.generateEnemyBuildings(enemyBases);

    // Game cycle.
    while (true) {
        GameState state = facade.getGameState();

        if (state == GameState::Defeat) {
            clearScreen();
            cout << "<<< GAME OVER >>>\n" << "Your base has been destroyed!\n";
            break;
        }

        if (state == GameState::Victory) {
            clearScreen();
            cout << "<<< VICTORY >>>\n"
                << "All enemy bases have been destroyed!\n";
            break;
        }

        // Player turn.
        int restored = facade.heal(playerBasePtr);

        if (restored > 0) {
            cout << "\nYou healed at your base!\n"
                << "Restored HP: " << restored << "\n"
                << "POWER SURGE ACTIVATED!\n"
                << "You will have 2 actions per turn for 3 turns.\n"
                << "\nPress Enter...";
            cin.get();
        }

        bool playerSurgeActive = playerBasePtr->isPowerSurgeActive();
        int playerActionsPerTurn = playerBasePtr->getActionsPerTurn();

        if (player->getActionPoints() == 0) player->setActionPoints(playerActionsPerTurn);
        bool exitRequested = false;
        bool loaded = false;

        while (player->getActionPoints() > 0) {

            clearScreen();

            cout << "<<< YOUR TURN >>>\n"
                << "Turn: " << facade.getTurnNumber() << "\n"
                << "Your hero: " << player->getType() << "\n"
                << "Resources: Swamp = " << playerBasePtr->getSwampResources()
                << ", Plains = " << playerBasePtr->getPlainsResources() << "\n";
            if (playerSurgeActive) {
                cout << "\n<<< POWER SURGE >>>\n"
                    << "Turns remaining: " << playerBasePtr->getPowerSurgeTurns() << "\n"
                    << "Actions: " << playerActionsPerTurn - player->getActionPoints() + 1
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
                << "\n11. Save game"
                << "\n12. Load game"
                << "\n0. Exit game"
                << "\n\nChoice (number or command, 'help' lists them): ";

            string command = readCommand();

            if (command == "exit") {
                exitRequested = true;
                break;
            }
            if (command == "attack") {
                command = chooseAttackCommand(facade, player);
            }
            else if (command == "research") {
                command = chooseResearchCommand(playerBasePtr);
            }
            else if (command == "build") {
                command = chooseBuildCommand();
            }
            else if (command == "save" || command == "load") {
                command = chooseFileCommand(command);
            }
            HandleResult result = facade.processInput(command);
            loaded = facade.takeLoadedFlag();

            if (!result.message.empty() || !result.actionTaken) {
                cout << "\n" << result.message << "\nPress Enter...";
                cin.get();
            }
            else if (facade.isLoggingToConsole()) {
                cout << "\nPress Enter...";
                cin.get();
            }

            if (loaded) break;
            if (!result.actionTaken)continue;
            player->spendActionPoint();
            facade.resolveDeaths();
            if (playerBasePtr->isDestroyed())break;

            int restored = facade.heal(playerBasePtr);
            if (restored > 0) {
                cout << "\nYou healed at your base!\n"
                    << "Restored HP: " << restored << "\n"
                    << "Power surge activated!\n"
                    << "It will be available from your next turn.\n"
                    << "\nPress Enter...";
                cin.get();
            }
        }


        if (exitRequested) {
            cout << "\nExit the game.\n";
            break;
        }

        if (loaded) {
            playerBasePtr = field.getPlayerBase();
            player = field.getPlayerUnit();
            enemyBases.clear();
            for (const auto& base : field.getBases()) {
                if (!base->isPlayerControlled()) enemyBases.push_back(base.get());
            }
            enemiesCount = static_cast<int>(enemyBases.size());
            continue;
        }

        if (playerSurgeActive) {
            playerBasePtr->tickPowerSurge();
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

            int enemyBaseX = field.getX(enemyBase);
            int enemyBaseY = field.getY(enemyBase);

            string enemyName = enemy->getType() + "#" + to_string(enemy->getId());

            int restored = facade.heal(enemyBase);

            if (restored > 0) {
                enemyLogs.push_back(enemyName + " heals at base! (Restored HP: " + to_string(restored) + ")");
            }

            bool surgeActive = enemyBase->isPowerSurgeActive();
            int actionsPerTurn = enemyBase->getActionsPerTurn();

            enemy->setCurrentOrder(StrategySelector::select(*enemy, *enemyBase));
            MovementStrategy* strategy = &aggressiveStrategy;
            if (enemy->getCurrentOrder() == UnitOrder::PowerSurge) strategy = &powerSurgeStrategy;
            else if (enemy->getCurrentOrder() == UnitOrder::Defensive) strategy = &defensiveStrategy;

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

                if (!result.message.empty()) {
                    enemyLogs.push_back(enemyName + ": " + result.message);
                }

                switch (result.type) {

                case ActionType::Attack:
                    enemyLogs.push_back(
                        enemyName + " attacks you! (Your HP: "
                        + to_string(player->getHealthValue())
                        + ", Armor: "
                        + to_string(player->getArmorValue()) + ")"
                    );
                    break;

                case ActionType::AttackBuilding:
                    enemyLogs.push_back(
                        enemyName + " attacks your "
                        + buildingTypeToString(result.building->getType())
                        + " building! (Building HP: "
                        + to_string(result.building->getHealth()) + ")"
                        + (result.building->isDestroyed() ? " The building was destroyed!" : "")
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

                int restored = facade.heal(enemyBase);

                if (restored > 0) {
                    enemyLogs.push_back(enemyName + " heals at base! (Restored HP: " + to_string(restored) + ")");
                }
            }

            if (surgeActive) enemyBase->tickPowerSurge();

            if (player->isDead()) break;
        }
        facade.resolveDeaths();
        facade.finishTurn();

        if (facade.isLoggingToConsole()) {
            cout << "\nEnemy turn finished. Press Enter to see the result...";
            cin.get();
        }

        // Enemy turn log.
        clearScreen();

        cout << "<<< ENEMY TURN RESULT >>>\n\n";

        field.printField();

        cout << "\nCombat log:\n";

        for (const string& log : enemyLogs) cout << log << "\n";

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
