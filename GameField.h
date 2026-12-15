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
#include "GameMediator.h"

class UnitFactory;

class GameField {
private:
    GameMediator mediator;
    friend class GameMediator;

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

public:
    GameField(int w, int h, int maxU);
    ~GameField();

    GameField(const GameField& other);
    GameField& operator=(const GameField& other);

    GameField(GameField&& other) noexcept;
    GameField& operator=(GameField&& other) noexcept;

    bool addUnit(std::unique_ptr<Unit> unit, int x, int y);
    bool removeUnit(Unit* unit);
    bool relocateUnit(Unit* unit, int x, int y);

    bool isEmpty() const;

    int getUnitsCount() const;
    int getWidth() const;
    int getHeight() const;
    int getX(Unit* unit) const;
    int getY(Unit* unit) const;
    int getmaxUnits() const;

    Unit* getUnitAt(int x, int y) const;
    int getDistance(Unit* from, Unit* to) const;
    int getDistance(Unit* from, Building* to) const;

    Unit* getPlayerUnit() const;
    void setPlayerUnit(Unit* unit);
    void printCell(int x, int y) const;
    void printField() const;
    void printAllUnitsInfo() const;
    void populate(UnitFactory* factory, int count);

    bool addBase(std::unique_ptr<Base> base, int x, int y);
    PlayerBase* getPlayerBase() const;
    const std::vector<std::unique_ptr<Base>>& getBases() const;

    Base* getBaseAt(int x, int y) const;
    int getX(Base* base) const;
    int getY(Base* base) const;

    bool addBuilding(std::unique_ptr<Building> building, int x, int y);
    bool removeBuilding(Building* building);
    void printBuildingsInfo() const;

    Building* getBuildingAt(int x, int y) const;
    int getX(Building* building) const;
    int getY(Building* building) const;

    const std::vector<std::unique_ptr<Building>>& getBuildings() const;

    bool isCellAvailableForBuilding(int x, int y) const;

    Terrain* getTerrainAt(int x, int y) const;
    void generateTerrain();

    void generateNeutralObjects();
    NeutralObject* getNeutralObjectAt(int x, int y) const;
    void removeNeutralObjectAt(int x, int y);

    GameMediator& getMediator();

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
