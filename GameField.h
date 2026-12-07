#pragma once

#include <vector>
#include <map>
#include <utility>
#include <iostream>
#include <memory>
#include <string>

#include "Unit.h"
#include "Base.h"
#include "PlayerBase.h"
#include "Building.h"
#include "TerrainMap.h"
#include "NeutralObject.h"

class UnitFactory;

class GameField {
private:
    std::vector<std::unique_ptr<Base>> bases;
    std::map<Base*, std::pair<int, int>> basePositions;

    std::vector<std::unique_ptr<Building>> buildings;
    std::map<Building*, std::pair<int, int>> buildingPositions;

    std::vector<std::unique_ptr<Unit>> units;
    std::vector<std::vector<Unit*>> grid;
    std::map<Unit*, std::pair<int, int>> positions;

    TerrainMap terrainMap;
    std::vector<std::vector<std::unique_ptr<NeutralObject>>> neutralObjects;

    int width;
    int height;
    int maxUnits;
    int currentUnitsCount;
    Unit* playerUnit = nullptr;

    void clear();
    void copyFrom(const GameField& other);

    bool removeUnit(Unit* unit);
    bool removeUnitID(int unitId);
    bool removeBuilding(Building* building);
    std::string interactWithNeutralObject(Unit* unit, int x, int y);
    std::string lastInteractionMessage;

public:
    GameField(int w, int h, int maxU);
    ~GameField();

    GameField(const GameField& other);
    GameField& operator=(const GameField& other);

    GameField(GameField&& other) noexcept;
    GameField& operator=(GameField&& other) noexcept;

    bool addUnit(std::unique_ptr<Unit> unit, int x, int y);
    bool updatePosition(Unit* unit, int newX, int newY);

    bool isEmpty() const;

    int getUnitsCount() const;
    int getWidth() const;
    int getHeight() const;
    int getX(Unit* unit) const;
    int getY(Unit* unit) const;
    int getmaxUnits() const;

    Unit* getUnitAt(int x, int y) const;

    void setPlayerUnit(Unit* unit);
    void printCell(int x, int y) const;
    void printField() const;
    void printAllUnitsInfo() const;
    void removeDeadUnits();
    void removeDestroyedBuildings();
    void populate(UnitFactory* factory, int count);

    bool addBase(std::unique_ptr<Base> base, int x, int y);
    PlayerBase* getPlayerBase() const;

    Base* getBaseAt(int x, int y) const;
    int getBaseX(Base* base) const;
    int getBaseY(Base* base) const;

    bool collectResource(Unit* unit, std::string& message);
    bool buildPlayerBuilding(
        BuildingType type,
        int x,
        int y,
        std::string& message
    );
    bool addBuilding(std::unique_ptr<Building> building, int x, int y);
    void printBuildingsInfo() const;

    Building* getBuildingAt(int x, int y) const;
    int getX(Building* building) const;
    int getY(Building* building) const;
    void updateBuildingPosition(Building* building, int x, int y);

    const std::vector<std::unique_ptr<Building>>& getBuildings() const;

    bool isCellAvailableForBuilding(int x, int y) const;

    Terrain* getTerrainAt(int x, int y) const;
    void generateTerrain();

    void generateNeutralObjects();
    std::string getLastInteractionMessage() const;
    void clearLastInteractionMessage();

    void generateEnemyBuildings(const std::vector<Base*>& enemyBases);

    class Iterator {
    private:
        const GameField* field;
        int curX, curY;

        void findNext();

    public:
        Iterator(const GameField* f, int x, int y);

        bool operator!=(const Iterator& other) const;
        void operator++();
        Unit* operator*() const;
    };

    Iterator begin() const;
    Iterator end() const;
};
