#pragma once
#include <vector>

struct MapData {
    int width = 0;
    int height = 0;
    int maxUnits = 0;
    std::vector<std::vector<int>> terrainTypes;
    std::vector<std::vector<int>> passable;
};
