#define NOMINMAX

#include <cstdlib>
#include <stdexcept>
#include <windows.h>
#include <algorithm>

#include "GameField.h"
#include "UnitFactory.h"
#include "Colors.h"
#include "TerrainProxy.h"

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
    positions.clear();
    grid.clear();
    terrainMap.clear();
    neutralObjects.clear();

    units.clear();

    basePositions.clear();
    bases.clear();

    playerUnit = nullptr;
    currentUnitsCount = 0;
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

    for (const auto& pair : other.basePositions) {
        Base* originalBase = pair.first;

        int x = pair.second.first;
        int y = pair.second.second;

        std::unique_ptr<Base> clonedBase =
            std::make_unique<Base>(*originalBase);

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
    }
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
    width(other.width),
    height(other.height),
    maxUnits(other.maxUnits),
    currentUnitsCount(other.currentUnitsCount),
    playerUnit(other.playerUnit) {

    other.width = 0;
    other.height = 0;
    other.maxUnits = 0;
    other.currentUnitsCount = 0;
    other.playerUnit = nullptr;
    other.terrainMap.clear();
}

GameField& GameField::operator=(GameField&& other) noexcept {
    if (this != &other) {
        clear();

        bases = std::move(other.bases);
        basePositions = std::move(other.basePositions);

        units = std::move(other.units);
        grid = std::move(other.grid);
        positions = std::move(other.positions);
        terrainMap = std::move(other.terrainMap);
        neutralObjects = std::move(other.neutralObjects);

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



void GameField::printField() const {
    for (int x = 0; x < width + 2; ++x)
        std::cout << "X ";

    std::cout << "\n";

    for (int y = 0; y < height; ++y) {
        std::cout << "X ";
        for (int x = 0; x < width; ++x) {
            if (grid[y][x] != nullptr) {
                if (grid[y][x] == playerUnit)std::cout << "U ";
                else std::cout << grid[y][x]->getSymbol() << " ";
            }
            else {
                Base* base = getBaseAt(x, y);
                if (base != nullptr) { printBaseSymbol(base->getColor()); }
                else if (neutralObjects[y][x] != nullptr) { printNeutralObjectSymbol(neutralObjects[y][x].get()); }
                else { printTerrainSymbol(getTerrainAt(x, y)); }
            }
        }
        std::cout << "X\n";
    }
    for (int x = 0; x < width + 2; ++x)
        std::cout << "X ";
}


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

void GameField::setPlayerUnit(Unit* unit) {
    playerUnit = unit;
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


Base* GameField::getBaseAt(int x, int y) const {
    for (const auto& pair : basePositions) {
        if (pair.second.first == x && pair.second.second == y)
            return pair.first;
    }

    return nullptr;
}

int GameField::getBaseX(Base* base) const {
    auto it = basePositions.find(base);

    if (it == basePositions.end())
        return -1;

    return it->second.first;
}

int GameField::getBaseY(Base* base) const {
    auto it = basePositions.find(base);

    if (it == basePositions.end())
        return -1;

    return it->second.second;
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