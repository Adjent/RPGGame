#define NOMINMAX

#include <cstdlib>
#include <stdexcept>
#include <windows.h>
#include <algorithm>
#include <cmath>

#include "GameField.h"
#include "UnitFactory.h"
#include "Colors.h"
#include "TerrainProxy.h"
#include "BuildingFactory.h"

void printBaseSymbol(BaseColor color) {
    switch (color) {
    case BaseColor::Red:
        std::cout << Colors::RED;
        break;

    case BaseColor::Blue:
        std::cout << Colors::CYAN;
        break;

    case BaseColor::Green:
        std::cout << Colors::BRIGHT_GREEN;
        break;

    case BaseColor::Yellow:
        std::cout << Colors::YELLOW;
        break;

    case BaseColor::Gray:
        std::cout << Colors::GRAY;
        break;
    }

    std::cout << "B " << Colors::RESET;
}

void printTerrainSymbol(const Terrain* terrain) {
    if (terrain == nullptr) {
        std::cout << ". ";
        return;
    }

    switch (terrain->getSymbol()) {
    case '~':
        std::cout << Colors::BLUE;
        break;

    case '^':
        std::cout << Colors::GRAY;
        break;

    case '.':
        std::cout << Colors::GREEN;
        break;
    }

    std::cout << terrain->getSymbol() << Colors::RESET << " ";
}

void printNeutralObjectSymbol(const NeutralObject* object) {
    if (object == nullptr) {
        std::cout << ". ";
        return;
    }

    std::string symbol = object->getSymbol();

    if (symbol == "0" || symbol == "/") {
        std::cout << Colors::RED;
    }
    else if (symbol == "X") {
        std::cout << Colors::DARK_RED;
    }
    else if (symbol == "\\") {
        std::cout << Colors::CYAN;
    }

    std::cout << symbol << Colors::RESET << " ";
}

void printBuildingSymbol(BuildingType type, BaseColor color) {
    switch (color) {
    case BaseColor::Red:
        std::cout << Colors::RED;
        break;

    case BaseColor::Blue:
        std::cout << Colors::CYAN;
        break;

    case BaseColor::Green:
        std::cout << Colors::BRIGHT_GREEN;
        break;

    case BaseColor::Yellow:
        std::cout << Colors::YELLOW;
        break;

    case BaseColor::Gray:
        std::cout << Colors::GRAY;
        break;
    }

    switch (type) {
    case BuildingType::Armorsmith:
        std::cout << "A ";
        break;

    case BuildingType::Weaponsmith:
        std::cout << "W ";
        break;

    case BuildingType::Hospital:
        std::cout << "H ";
        break;
    }

    std::cout << Colors::RESET;
}

GameField::GameField(int w, int h, int maxU) : terrainMap(w, h), width(w), height(h), maxUnits(maxU), currentUnitsCount(0) {
    grid.resize(height, std::vector<Unit*>(width, nullptr));
    neutralObjects.resize(height);

    for (int y = 0; y < height; ++y)
        neutralObjects[y].resize(width);
}

GameField::~GameField() {
    clear();
}

void GameField::clear() {
    buildings.clear();
    buildingPositions.clear();

    positions.clear();
    grid.clear();

    terrainMap.clear();
    neutralObjects.clear();

    units.clear();

    basePositions.clear();
    bases.clear();

    playerUnit = nullptr;
    currentUnitsCount = 0;
    lastInteractionMessage.clear();
}


void GameField::copyFrom(const GameField& other) {
    terrainMap = other.terrainMap;
    width = other.width;
    height = other.height;
    maxUnits = other.maxUnits;
    currentUnitsCount = 0;
    playerUnit = nullptr;

    grid.resize(height, std::vector<Unit*>(width, nullptr));
    neutralObjects.resize(height);

    for (int y = 0; y < height; ++y) {
        neutralObjects[y].resize(width);

        for (int x = 0; x < width; ++x) {
            if (other.neutralObjects[y][x] != nullptr) {
                neutralObjects[y][x] =
                    other.neutralObjects[y][x]->clone();
            }
        }
    }
    //units
    std::map<const Unit*, Unit*> unitCopies;

    for (const auto& pair : other.positions) {
        Unit* originalUnit = pair.first;
        int x = pair.second.first;
        int y = pair.second.second;

        std::unique_ptr<Unit> clonedUnit = originalUnit->clone();
        Unit* clonedUnitPtr = clonedUnit.get();

        if (!addUnit(std::move(clonedUnit), x, y)) {
            throw std::runtime_error("Failed to copy unit");
        }

        unitCopies[originalUnit] = clonedUnitPtr;
    }

    if (other.playerUnit != nullptr) {
        auto it = unitCopies.find(other.playerUnit);
        if (it != unitCopies.end()) {
            playerUnit = it->second;
        }
    }
    //bases
    std::map<const Base*, Base*> baseCopies;
    for (const auto& pair : other.basePositions) {
        Base* originalBase = pair.first;

        int x = pair.second.first;
        int y = pair.second.second;

        std::unique_ptr<Base> clonedBase = originalBase->clone();
        Base* clonedBasePtr = clonedBase.get();
        Unit* originalUnit = originalBase->getUnit();

        if (originalUnit != nullptr) {
            auto it = unitCopies.find(originalUnit);

            if (it == unitCopies.end()) {
                throw std::runtime_error(
                    "Failed to find copied unit for base"
                );
            }

            clonedBase->setUnit(it->second, false);
        }

        bases.push_back(std::move(clonedBase));
        basePositions[clonedBasePtr] = { x, y };
        baseCopies[originalBase] = clonedBasePtr;
    }
    //buildings
    for (const auto& originalBuilding : other.buildings) {
        Building* oldBuilding = originalBuilding.get();
        auto positionIt = other.buildingPositions.find(oldBuilding);
        
        if (positionIt == other.buildingPositions.end())continue;

        int x = positionIt->second.first;
        int y = positionIt->second.second;
        Base* oldBase = originalBuilding->getOwnerBase();
        auto baseIt = baseCopies.find(oldBase);
        Base* newBase = baseIt != baseCopies.end() ? baseIt->second : nullptr;
        Unit* oldUnit = oldBase ? oldBase->getUnit() : nullptr;
        Unit* newUnit = nullptr;

        if (oldUnit != nullptr) {
            auto unitIt = unitCopies.find(oldUnit);
            if (unitIt != unitCopies.end()) {
                newUnit = unitIt->second;
            }
        }

        std::unique_ptr<Building> clonedBuilding = originalBuilding->clone(newBase, newUnit);
        Building* clonedBuildingPtr = clonedBuilding.get();

        buildings.push_back(std::move(clonedBuilding));
        buildingPositions[clonedBuildingPtr] = { x, y };
    }

    lastInteractionMessage = other.lastInteractionMessage;
}

GameField::GameField(const GameField& other)
    : terrainMap(0, 0), 
    width(0),
    height(0),
    maxUnits(0),
    currentUnitsCount(0) {
    copyFrom(other);
}

GameField& GameField::operator=(const GameField& other) {
    if (this != &other) {
        clear();
        copyFrom(other);
    }

    return *this;
}

GameField::GameField(GameField&& other) noexcept
    : bases(std::move(other.bases)),
    basePositions(std::move(other.basePositions)),
    units(std::move(other.units)),
    grid(std::move(other.grid)),
    positions(std::move(other.positions)),
    terrainMap(std::move(other.terrainMap)),
    neutralObjects(std::move(other.neutralObjects)),
    lastInteractionMessage(std::move(other.lastInteractionMessage)),
    buildings(std::move(other.buildings)),
    buildingPositions(std::move(other.buildingPositions)),
    width(other.width),
    height(other.height),
    maxUnits(other.maxUnits),
    currentUnitsCount(other.currentUnitsCount),
    playerUnit(other.playerUnit) 
{

    other.width = 0;
    other.height = 0;
    other.maxUnits = 0;
    other.currentUnitsCount = 0;
    other.playerUnit = nullptr;

    other.terrainMap.clear();
    other.buildingPositions.clear();
}

GameField& GameField::operator=(GameField&& other) noexcept {
    if (this != &other) {
        clear();

        bases = std::move(other.bases);
        basePositions = std::move(other.basePositions);

        buildings = std::move(other.buildings);
        buildingPositions = std::move(other.buildingPositions);

        units = std::move(other.units);
        grid = std::move(other.grid);
        positions = std::move(other.positions);

        terrainMap = std::move(other.terrainMap);
        neutralObjects = std::move(other.neutralObjects);
        lastInteractionMessage = std::move(other.lastInteractionMessage);

        width = other.width;
        height = other.height;
        maxUnits = other.maxUnits;
        currentUnitsCount = other.currentUnitsCount;
        playerUnit = other.playerUnit;

        other.width = 0;
        other.height = 0;
        other.maxUnits = 0;
        other.currentUnitsCount = 0;
        other.playerUnit = nullptr;
        other.terrainMap.clear();

    }

    return *this;
}

void GameField::printCell(int x, int y) const {
    if (grid[y][x] != nullptr) {
        if (grid[y][x] == playerUnit) std::cout << "U ";
        else std::cout << grid[y][x]->getSymbol() << " ";
        return;
    }

    if (Base* base = getBaseAt(x, y)) {
        printBaseSymbol(base->getColor());
        return;
    }

    if (Building* building = getBuildingAt(x, y)) {
        Base* owner = building->getOwnerBase();
        BaseColor color = owner != nullptr ? owner->getColor() : BaseColor::Gray;
        printBuildingSymbol(building->getType(), color);
        return;
    }

    if (neutralObjects[y][x] != nullptr) {
        printNeutralObjectSymbol(neutralObjects[y][x].get());
        return;
    }

    printTerrainSymbol(getTerrainAt(x, y));
}

void GameField::printField() const {
    for (int x = 0; x < width + 2; ++x)
        std::cout << "X ";
    std::cout << "\n";
    for (int y = 0; y < height; ++y) {
        std::cout << "X ";
        for (int x = 0; x < width; ++x) {
            printCell(x, y);
        }
        std::cout << "X\n";
    }
    for (int x = 0; x < width + 2; ++x)
        std::cout << "X ";
    std::cout << "\n";
}

//units
bool GameField::addUnit(std::unique_ptr<Unit> unit, int x, int y) {
    if (!unit || x < 0 || x >= width || y < 0 || y >= height) return false;
    if (currentUnitsCount >= maxUnits || grid[y][x] != nullptr) return false;

    Unit* rawUnit = unit.get();
    grid[y][x] = rawUnit;
    positions[rawUnit] = { x, y };
    units.push_back(std::move(unit));
    currentUnitsCount++;
    return true;
}

bool GameField::removeUnit(Unit* unit) {
    if (unit == nullptr)
        return false;
    auto it = positions.find(unit);

    if (it == positions.end())
        return false;

    int x = it->second.first;
    int y = it->second.second;

    grid[y][x] = nullptr;
    positions.erase(it);

    for (auto ownerIt = units.begin(); ownerIt != units.end(); ++ownerIt) {
        if (ownerIt->get() == unit) {
            units.erase(ownerIt);
            currentUnitsCount--;
            return true;
        }
    }

    return false;
}

bool GameField::removeUnitID(int unitId) {
    for (const auto& unit : units) {
        if (unit->getId() == unitId) {
            removeUnit(unit.get());
            return true;
        }
    }
    return false;
}
bool GameField::updatePosition(Unit* unit, int newX, int newY) {
    lastInteractionMessage.clear();
    if (unit == nullptr)
        return false;
    if (newX < 0 || newX >= width || newY < 0 || newY >= height) {
        return false;
    }
    if (grid[newY][newX] != nullptr)
        return false;

    Terrain* currentTerrain = getTerrainAt(newX, newY);
    if (currentTerrain == nullptr || !currentTerrain->canEnter())
        return false;
    auto it = positions.find(unit);
    if (it == positions.end())
        return false;

    int oldX = it->second.first;
    int oldY = it->second.second;
    grid[oldY][oldX] = nullptr;
    grid[newY][newX] = unit;
    positions[unit] = { newX, newY };

    unit->setInSwamp(currentTerrain->getSymbol() == '~');
    lastInteractionMessage = interactWithNeutralObject(unit, newX, newY);
    return true;
}

int GameField::getUnitsCount()const {
    return currentUnitsCount;
}

int GameField::getHeight()const {
    return height;
}

int GameField::getWidth()const {
    return width;
}

int GameField::getmaxUnits()const {
    return maxUnits;
}

int GameField::getX(Unit* unit) const {
    auto it = positions.find(unit);
    return (it != positions.end()) ? it->second.first : -1;
}

int GameField::getY(Unit* unit) const {
    auto it = positions.find(unit);
    return (it != positions.end()) ? it->second.second : -1;
}

Unit* GameField::getUnitAt(int x, int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height) return nullptr;
    return grid[y][x];
}

bool GameField::isEmpty() const {
    return currentUnitsCount == 0;
}

void GameField::setPlayerUnit(Unit* unit) {
    playerUnit = unit;
}

void GameField::printAllUnitsInfo() const {
    std::cout << "All units on the field:\n";
    int count = 0;

    for (const Unit* u : *this) {
        if (u == playerUnit)std::cout << "Your hero: ";
        u->printInfo();
        count++;
    }

    if (count == 0) {
        std::cout << "No units on the field.\n";
    }
    else {
        std::cout << "Total units: " << count << "\n";
    }
}

void GameField::removeDeadUnits() {
    std::vector<Unit*> deadUnits;

    for (Unit* u : *this) {
        if (u->isDead()) {
            deadUnits.push_back(u);
        }
    }

    for (Unit* dead : deadUnits) {
        removeUnit(dead);
    }
}

void GameField::populate(UnitFactory* factory, int count) {
    if (!factory || width <= 0 || height <= 0 || count <= 0)
        return;

    int placed = 0;
    int attempts = 0;
    int maxAttempts = width * height * 2;

    while (placed < count && attempts < maxAttempts) {
        int randX = rand() % width;
        int randY = rand() % height;

        if (grid[randY][randX] == nullptr) {
            std::unique_ptr<Unit> newUnit = factory->create();

            if (addUnit(std::move(newUnit), randX, randY)) {
                placed++;
            }
        }

        attempts++;
    }
}

//iterator
GameField::Iterator::Iterator(const GameField* f, int x, int y)
    : field(f), curX(x), curY(y) {
    findNext();
}

bool GameField::Iterator::operator!=(const Iterator& other) const {
    return field != other.field || curX != other.curX || curY != other.curY;
}

void GameField::Iterator::findNext() {
    while (curY < field->height) {
        if (curX >= field->width) {
            curX = 0;
            curY++;
            continue;
        }
        if (field->grid[curY][curX] != nullptr) return;
        curX++;
    }
}

void GameField::Iterator::operator++() {
    curX++;
    findNext();
}

Unit* GameField::Iterator::operator*() const {
    return field->grid[curY][curX];
}

GameField::Iterator GameField::begin() const {
    return Iterator(this, 0, 0);
}

GameField::Iterator GameField::end() const {
    return Iterator(this, 0, height);
}

//bases
bool GameField::addBase(std::unique_ptr<Base> base, int x, int y) {
    if (!base)
        return false;

    if (x < 0 || x >= width || y < 0 || y >= height)
        return false;
    for (const auto& pair : basePositions) {
        if (pair.second.first == x && pair.second.second == y)
            return false;
    }

    Base* basePtr = base.get();

    bases.push_back(std::move(base));
    basePositions[basePtr] = { x, y };

    return true;
}

PlayerBase* GameField::getPlayerBase() const {
    for (const auto& base : bases) {
        if (base->isPlayerControlled()) {
            return static_cast<PlayerBase*>(base.get());
        }
    }

    return nullptr;
}

Base* GameField::getBaseAt(int x, int y) const {
    for (const auto& pair : basePositions) {
        if (pair.second.first == x && pair.second.second == y)
            return pair.first;
    }

    return nullptr;
}

int GameField::getBaseX(Base* base) const {
    auto it = basePositions.find(base);
    return it == basePositions.end() ? -1 : it->second.first;
}

int GameField::getBaseY(Base* base) const {
    auto it = basePositions.find(base);
    return it == basePositions.end() ? -1 : it->second.second;
}

//buildings
bool GameField::collectResource(Unit* unit, std::string& message) {
    if (!unit || unit != playerUnit) {
        message = "Only the player can collect resources.";
        return false;
    }
    int x = getX(unit);
    int y = getY(unit);

    if (x < 0 || y < 0)return false;

    Terrain* terrain = getTerrainAt(x, y);
    PlayerBase* playerBase = getPlayerBase();

    if (!terrain || !playerBase)
        return false;
    if (terrain->getSymbol() == '~') {
        playerBase->addSwampResource();
        message = "Collected 1 swamp resource. It was added directly to your base.";
    }
    else if (terrain->getSymbol() == '.') {
        playerBase->addPlainsResource();
        message = "Collected 1 plains resource. It was added directly to your base.";
    }
    else {
        message = "Resources can only be collected on plains or swamp.";
        return false;
    }

    return true;
}

int GameField::getX(Building* building) const {
    auto it = buildingPositions.find(building);
    return it != buildingPositions.end() ? it->second.first : -1;
}

int GameField::getY(Building* building) const {
    auto it = buildingPositions.find(building);
    return it != buildingPositions.end() ? it->second.second : -1;
}

void GameField::updateBuildingPosition(Building* building, int x, int y) {
    if (building == nullptr)return;
    if (x < 0 || x >= width || y < 0 || y >= height)return;
    buildingPositions[building] = { x, y };
}

bool GameField::isCellAvailableForBuilding(int x, int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height)return false;
    Unit* unit = grid[y][x];
    if (unit != nullptr && unit != playerUnit)return false;
    if (getBaseAt(x, y) != nullptr)return false;
    

    Building* existing = getBuildingAt(x, y);

    if (existing != nullptr && !existing->isDestroyed())return false;

    Terrain* terrain = getTerrainAt(x, y);

    return terrain != nullptr && terrain->canEnter();
}


bool GameField::buildPlayerBuilding(
    BuildingType type,
    int x,
    int y,
    std::string& message
) {
    PlayerBase* base = getPlayerBase();

    if (!base || base->isDestroyed()) {
        message = "Player base is unavailable.";
        return false;
    }

    if (!base->isBuildingResearched(type)) {
        message = "You must research this building first.";
        return false;
    }

    if (!isCellAvailableForBuilding(x, y)) {
        message = "This cell is not available for building.";
        return false;
    }

    if (getX(playerUnit) != x || getY(playerUnit) != y) {
        message = "You can only build on your current position.";
        return false;
    }

    if (x < 0 || x >= width || y < 0 || y >= height) {
        message = "Invalid building position.";
        return false;
    }

    if (getBaseAt(x, y) != nullptr) {
        message = "You cannot build on a base.";
        return false;
    }

    Building* existing = getBuildingAt(x, y);

    if (existing != nullptr && !existing->isDestroyed()) {
        message = "There is already a building here.";
        return false;
    }

    Terrain* terrain = getTerrainAt(x, y);

    if (!terrain || !terrain->canEnter()) {
        message = "You cannot build on this terrain.";
        return false;
    }
    int swampCost = 0;
    int plainsCost = 0;

    switch (type) {
    case BuildingType::Armorsmith:
        swampCost = 5;
        break;
    case BuildingType::Weaponsmith:
        plainsCost = 5;
        break;
    case BuildingType::Hospital:
        swampCost = 2;
        plainsCost = 2;
        break;
    default:
        message = "Invalid building type.";
        return false;
    }

    if (!base->hasEnoughResources(swampCost, plainsCost)) {
        message = "Not enough resources for this building.";
        return false;
    }
    if (!playerUnit || playerUnit->isDead()) {
        message = "Player unit is unavailable.";
        return false;
    }

    std::unique_ptr<Building> newBuilding =BuildingFactory::create(type, base, playerUnit);

    if (!newBuilding) {
        message = "Failed to create building.";
        return false;
    }
    if (!base->spendResources(swampCost, plainsCost)) {
        message = "Not enough resources for this building.";
        return false;
    }

    Building* buildingPtr = newBuilding.get();
    buildings.push_back(std::move(newBuilding));
    buildingPositions[buildingPtr] = { x, y };
    message = "Building constructed successfully!";
    return true;
}


bool GameField::addBuilding(
    std::unique_ptr<Building> building,
    int x,
    int y
) {
    if (!building || !isCellAvailableForBuilding(x, y))return false;
    Building* buildingPtr = building.get();
    buildings.push_back(std::move(building));
    buildingPositions[buildingPtr] = { x, y };
    return true;
}


Building* GameField::getBuildingAt(int x, int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height)
        return nullptr;

    for (const auto& building : buildings) {
        auto it = buildingPositions.find(building.get());

        if (it != buildingPositions.end() &&
            it->second.first == x &&
            it->second.second == y) {
            return building.get();
        }
    }

    return nullptr;
}


const std::vector<std::unique_ptr<Building>>&
GameField::getBuildings() const {
    return buildings;
}

bool GameField::removeBuilding(Building* building) {
    if (building == nullptr)return false;
    auto it = buildingPositions.find(building);
    if (it == buildingPositions.end())return false;
    buildingPositions.erase(it);

    for (auto buildingIt = buildings.begin(); buildingIt != buildings.end(); ++buildingIt) {
        if (buildingIt->get() == building) {
            buildings.erase(buildingIt);
            return true;
        }
    }
    return false;
}


void GameField::generateEnemyBuildings(
    const std::vector<Base*>& enemyBases
) {
    for (int i = 0; i < enemyBases.size(); ++i) {
        Base* enemyBase = enemyBases[i];
        if (!enemyBase || enemyBase->isDestroyed())
            continue;

        int corner = i + 1;
        bool placed = false;

        for (int attempt = 0; attempt < width * height * 4 && !placed; ++attempt) {
            int x = rand() % width;
            int y = rand() % height;
            bool correctQuarter = false;

            if (corner == 1)correctQuarter = x >= width / 2 && y >= height / 2;
            if (corner == 2)correctQuarter = x >= width / 2 && y < height / 2;
            if (corner == 3)correctQuarter = x < width / 2 && y >= height / 2;
            if (!correctQuarter || !isCellAvailableForBuilding(x, y))continue;

            BuildingType type = static_cast<BuildingType>(rand() % 3);

            std::unique_ptr<Building> building = BuildingFactory::create(type, enemyBase, enemyBase->getUnit());

            placed = addBuilding(std::move(building), x, y);
        }

        if (!placed) {std::cout << "Warning: could not place a building for " << enemyBase->getName() << "\n";}
    }
}


void GameField::printBuildingsInfo() const {
    std::cout << "\n<<< BUILDINGS INFO >>>\n";
    if (buildings.empty()) {
        std::cout << "No buildings on the field.\n";
        return;
    }
    for (const auto& building : buildings) {
        int x = getX(building.get());
        int y = getY(building.get());
        std::cout << "\nBuilding: ";
        switch (building->getType()) {
        case BuildingType::Hospital:
            std::cout << "Hospital";
            break;
        case BuildingType::Weaponsmith:
            std::cout << "Weaponsmith";
            break;
        case BuildingType::Armorsmith:
            std::cout << "Armorsmith";
            break;
        }
        std::cout << "\nPosition: (" << x << ", " << y << ")"
            << "\nHealth: " << building->getHealth();

        Base* ownerBase = building->getOwnerBase();
        if (ownerBase) {
            std::cout << "\nOwner: " << ownerBase->getName();
        }
        Unit* ownerUnit = building->getOwnerUnit();
        if (ownerUnit) {
            std::cout << "\nOwner unit: "
                << ownerUnit->getType()
                << "#" << ownerUnit->getId();
        }
        std::cout << "\n";
    }
}

//terry
Terrain* GameField::getTerrainAt(int x, int y) const {
    return terrainMap.getTerrainAt(x, y);
}

void GameField::generateTerrain() {
    terrainMap.generateTerrain(*this);
}

//NeutralObject
void GameField::generateNeutralObjects() {
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            neutralObjects[y][x].reset();
        }
    }

    std::vector<std::unique_ptr<NeutralObject>> objects;
    for (int i = 0; i < 3; ++i)objects.push_back(std::make_unique<HealingObject>());
    for (int i = 0; i < 5; ++i)objects.push_back(std::make_unique<TrapObject>());
    objects.push_back(std::make_unique<ArmorUpgradeObject>());
    objects.push_back(std::make_unique<WeaponUpgradeObject>());

    int placed = 0;
    int maxAttempts = width * height * 10;

    for (auto& object : objects) {
        int attempts = 0;
        std::cout << "Creating object: " << object->getSymbol() << '\n';
        while (attempts < maxAttempts) {
            int x = rand() % width;
            int y = rand() % height;

            attempts++;

            if (grid[y][x] != nullptr)
                continue;
            if (getBaseAt(x, y) != nullptr)
                continue;
            if (neutralObjects[y][x] != nullptr)
                continue;
            Terrain* currentTerrain = getTerrainAt(x, y);
            if (currentTerrain == nullptr ||
                currentTerrain->getSymbol() != '.')
                continue;
            neutralObjects[y][x] = std::move(object);
            placed++;
            break;
        }
    }
    std::cout << "Neutral objects placed: "
        << placed << "/10\n";
}

std::string GameField::interactWithNeutralObject(Unit* unit, int x, int y) {
    if (unit == nullptr)
        return "";
    if (neutralObjects[y][x] == nullptr)
        return "";

    std::string message = neutralObjects[y][x]->apply(unit);

    if (neutralObjects[y][x]->disappearsAfterUse()) {
        neutralObjects[y][x].reset();
    }
    return message;
}

std::string GameField::getLastInteractionMessage() const {
    return lastInteractionMessage;
}

void GameField::clearLastInteractionMessage() {
    lastInteractionMessage.clear();
}

void GameField::removeDestroyedBuildings() {
    std::vector<Building*> destroyedBuildings;

    for (const auto& building : buildings) {
        if (building->isDestroyed()) {
            destroyedBuildings.push_back(building.get());
        }
    }

    for (Building* building : destroyedBuildings) {
        removeBuilding(building);
    }
}