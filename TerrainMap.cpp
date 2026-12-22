#include "TerrainMap.h"
#include "GameField.h"

#include "Plains.h"
#include "Swamp.h"
#include "Mountains.h"
#include "TerrainProxy.h"

#include <cstdlib>
#include <algorithm>
#include <utility>

TerrainMap::TerrainMap(int w, int h) : width(w), height(h) {
    terrain.resize(height);
    for (int y = 0; y < height; ++y)
        terrain[y].resize(width);
}

TerrainMap::TerrainMap(const TerrainMap& other) : width(other.width), height(other.height) {
    terrain.resize(height);

    for (int y = 0; y < height; ++y) {
        terrain[y].resize(width);
        for (int x = 0; x < width; ++x) {
            if (other.terrain[y][x] != nullptr)
                terrain[y][x] = other.terrain[y][x]->clone();
        }
    }
}

TerrainMap& TerrainMap::operator=(const TerrainMap& other) {
    if (this != &other) {
        width = other.width;
        height = other.height;
        terrain.clear();
        terrain.resize(height);

        for (int y = 0; y < height; ++y) {
            terrain[y].resize(width);
            for (int x = 0; x < width; ++x) {
                if (other.terrain[y][x] != nullptr)
                    terrain[y][x] = other.terrain[y][x]->clone();
            }
        }
    }

    return *this;
}

void TerrainMap::clear() {
    terrain.clear();
    width = 0;
    height = 0;
}

Terrain* TerrainMap::getTerrainAt(int x, int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height)
        return nullptr;
    return terrain[y][x].get();
}

void TerrainMap::setTerrain(int x, int y, std::unique_ptr<Terrain> cell) {
    if (x < 0 || x >= width || y < 0 || y >= height) return;
    terrain[y][x] = std::move(cell);
}

void TerrainMap::generateTerrain(const GameField& field) {
    terrain.clear();
    terrain.resize(height);

    for (int y = 0; y < height; ++y)terrain[y].resize(width);

    int totalCells = width * height;
    int swampCount = static_cast<int>(totalCells * 0.20 + 0.5);
    int mountainCount = static_cast<int>(totalCells * 0.10 + 0.5);

    generateTerrainGroups(swampCount, true, field);
    generateTerrainGroups(mountainCount, false, field);

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            if (terrain[y][x] == nullptr) {
                terrain[y][x] = std::make_unique<TerrainProxy>(std::make_unique<Plains>(), true);
            }
        }
    }
}

void TerrainMap::generateTerrainGroups(
    int targetCount,
    bool swamp,
    const GameField& field
) {
    int placed = 0;
    int attempts = 0;
    int maxAttempts = width * height * 50;
    const int dx[] = { 0, 0, -1, 1 };
    const int dy[] = { -1, 1, 0, 0 };

    while (placed < targetCount && attempts < maxAttempts) {
        attempts++;
        int startX = rand() % width;
        int startY = rand() % height;

        if (!swamp) {
            if (startX == 0 || startY == 0 || startX == width - 1 || startY == height - 1)continue;
        }
        if (field.getUnitAt(startX, startY) != nullptr)
            continue;
        if (field.getBaseAt(startX, startY) != nullptr)
            continue;
        if (terrain[startY][startX] != nullptr)
            continue;

        int groupSize = 3 + rand() % 4;
        groupSize = std::min(groupSize, targetCount - placed);

        std::vector<std::pair<int, int>> group;

        if (swamp) {
            terrain[startY][startX] =
                std::make_unique<TerrainProxy>(
                    std::make_unique<Swamp>(), true);
        }
        else {
            terrain[startY][startX] =
                std::make_unique<TerrainProxy>(
                    std::make_unique<Mountains>(), false);
        }
        group.push_back({ startX, startY });
        placed++;

        while (static_cast<int>(group.size()) < groupSize) {
            bool added = false;
            for (int i = 0; i < 50 && !added; ++i) {
                int index = rand() % group.size();
                int x = group[index].first;
                int y = group[index].second;
                int direction = rand() % 4;
                int newX = x + dx[direction];
                int newY = y + dy[direction];

                if (newX < 0 || newX >= width || newY < 0 || newY >= height)continue;
                if (!swamp) {
                    if (newX == 0 || newY == 0 || newX == width - 1 || newY == height - 1)continue;
                }

                if (field.getUnitAt(newX, newY) != nullptr)continue;
                if (field.getBaseAt(newX, newY) != nullptr)continue;

                if (terrain[newY][newX] != nullptr)continue;
                if (swamp) { terrain[newY][newX] = std::make_unique<TerrainProxy>(std::make_unique<Swamp>(), true); }
                else { terrain[newY][newX] = std::make_unique<TerrainProxy>(std::make_unique<Mountains>(), false); }

                group.push_back({ newX, newY });
                placed++;
                added = true;
            }

            if (!added)
                break;
        }
    }
}
