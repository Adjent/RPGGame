
#pragma once

#include "Terrain.h"
#include <vector>
#include <memory>

class GameField;

class TerrainMap {
private:
    std::vector<std::vector<std::unique_ptr<Terrain>>> terrain;
    int width;
    int height;
    void generateTerrainGroups(int targetCount, bool swamp, const GameField& field);

public:
    TerrainMap(int w, int h);
    TerrainMap(const TerrainMap& other);
    TerrainMap& operator=(const TerrainMap& other);
    TerrainMap(TerrainMap&& other) noexcept = default;
    TerrainMap& operator=(TerrainMap&& other) noexcept = default;
    Terrain* getTerrainAt(int x, int y) const;
    void generateTerrain(const GameField& field);
    void clear();
};
