#pragma once

#include <string>
#include <vector>
#include <memory>

#include "Building.h"
#include "GameMediator.h"
#include "MoveResult.h"
#include "Handler.h"
#include "LoggingProxy.h"
#include "GameEngine.h"

class GameField;
class Unit;
class Base;
class PlayerBase;
class UnitFactory;

class GameFacade {
private:
    GameField& field;
    Handler* inputChain;
    std::shared_ptr<LoggingProxy> logger;
    GameEngine engine;
    bool gameLoaded = false;

public:
    GameFacade(GameField& field, std::shared_ptr<LoggingProxy> logger = std::make_shared<LoggingProxy>());

    void setInputChain(Handler* firstHandler);
    HandleResult processInput(std::string& input);

    bool createUnit(Base* base, UnitFactory* factory, int x, int y);
    bool produceUnit(Base* base, UnitFactory* factory, std::string& message);
    MoveResult moveUnit(Unit* unit, int newX, int newY);

    bool attack(Unit* attacker, Unit* target);
    bool attack(Unit* attacker, Building* building);
    std::vector<AttackTarget> getTargetsInRange(Unit* attacker);
    void printTargets(const std::vector<AttackTarget>& targets);

    bool collectResources(Unit* unit, std::string& message);
    bool distributeResources(int swamp, int plains, std::string& message);

    int heal(Base* base);

    bool buildBuilding(BuildingType type, std::string& message);
    bool research(BuildingType type, std::string& message);
    void generateEnemyBuildings(const std::vector<Base*>& enemyBases);

    void resolveDeaths();
    GameState getGameState();
    std::string getStatus();
    void finishTurn() { engine.finishTurn(); }

    void printUnitsInfo();
    void printBuildingsInfo();
    Unit* getPlayerUnit() const;
    PlayerBase* getPlayerBase() const;
    int getX(Unit* unit) const;
    int getY(Unit* unit) const;
    int getTurnNumber() const { return engine.getTurnNumber(); }

    bool setLogger(const std::string& type, const std::string& argument, std::string& message);
    bool setLogFormat(const std::string& type, std::string& message);
    std::shared_ptr<ILogger> getLogger() const;
    bool isLoggingToConsole() const;
    bool clearLog(std::string& message);

    bool saveGame(const std::string& filename, std::string& message);
    bool loadGame(const std::string& filename, std::string& message);
    bool takeLoadedFlag();
};
