#pragma once
#include <string>
#include <vector>

#include "Building.h"
#include "GameMediator.h"
#include "MoveResult.h"
#include "Handler.h"

class GameField;
class Unit;
class Base;
class PlayerBase;
class UnitFactory;

class GameFacade {
private:
    GameField& field;
    Handler* inputChain;

public:
    GameFacade(GameField& field);

    void setInputChain(Handler* firstHandler);
    HandleResult processInput(std::string& input);

    bool createUnit(Base* base, UnitFactory* factory, int x, int y);
    bool produceUnit(Base* base, UnitFactory* factory, std::string& message);
    MoveResult moveUnit(Unit* unit, int newX, int newY);
    bool attack(Unit* attacker, Unit* target);
    bool attack(Unit* attacker, Building* building);
    bool collectResources(Unit* unit, std::string& message);
    int heal(Base* base);
    bool buildBuilding(BuildingType type, std::string& message);
    bool research(BuildingType type, std::string& message);
    bool distributeResources(int swamp, int plains, std::string& message);
    std::string getStatus();

    void generateEnemyBuildings(const std::vector<Base*>& enemyBases);
    void resolveDeaths();
    GameState getGameState();

    std::vector<AttackTarget> getTargetsInRange(Unit* attacker);
    void printTargets(const std::vector<AttackTarget>& targets);
    void printUnitsInfo();
    void printBuildingsInfo();
    Unit* getPlayerUnit() const;
    PlayerBase* getPlayerBase() const;
    int getX(Unit* unit) const;
    int getY(Unit* unit) const;
};
