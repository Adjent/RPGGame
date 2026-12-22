#pragma once
#include <string>
#include <vector>

struct GameProgressData {
    int turnNumber = 1;
    int playerUnitId = 0;
    int nextUnitId = 1;
    std::vector<std::string> activeMissions;
};
