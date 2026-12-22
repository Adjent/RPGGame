#pragma once

#include <vector>
#include <memory>

#include "Terrain.h"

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
    void setTerrain(int x, int y, std::unique_ptr<Terrain> cell);
    void generateTerrain(const GameField& field);
    void clear();
};
