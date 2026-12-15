#pragma once
#include <vector>
#include <string>

#include "Building.h"
#include "MoveResult.h"

class GameField;
class Unit;
class Base;
class UnitFactory;

struct AttackTarget {
    Unit* unit = nullptr;
    Building* building = nullptr;
};

enum class GameState {
    Running,
    Victory,
    Defeat
};

class GameMediator {
private:

    bool placeBuilding(
        GameField& field,
        BuildingType type,
        Base* base,
        Unit* unit,
        int x,
        int y
    );

    bool isEnemyBuilding(
        GameField& field,
        Unit* attacker,
        Building* building
    );

    std::string interactWithNeutralObject(
        GameField& field,
        Unit* unit,
        int x,
        int y
    );

    void removeDeadUnits(GameField& field);

    void removeDestroyedBuildings(GameField& field);
public:
    bool buildPlayerBuilding(
        GameField& field,
        BuildingType type,
        std::string& message
    );

    void generateEnemyBuildings(
        GameField& field,
        const std::vector<Base*>& enemyBases
    );

    bool collectResource(
        GameField& field,
        Unit* unit,
        std::string& message
    );

    bool createUnit(
        GameField& field,
        Base* base,
        UnitFactory* factory,
        int x,
        int y
    );

    bool produceUnit(
        GameField& field,
        Base* base,
        UnitFactory* factory
    );

    MoveResult moveUnit(
        GameField& field,
        Unit* unit,
        int newX,
        int newY
    );

    bool attackUnit(
        GameField& field,
        Unit* attacker,
        Unit* target
    );

    bool attackBuilding(
        GameField& field,
        Unit* attacker,
        Building* building
    );

    std::vector<AttackTarget> getTargetsInRange(
        GameField& field,
        Unit* attacker
    );

    Building* findBuildingInRange(
        GameField& field,
        Unit* attacker
    );

    int healAtBase(
        GameField& field,
        Base* base
    );

    void resolveDeaths(GameField& field);

    GameState getGameState(GameField& field);

};
