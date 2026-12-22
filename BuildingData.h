#pragma once
#include <string>

struct BuildingData {
    std::string type;
    int health = 0;
    int x = 0;
    int y = 0;
    int order = 0;
    bool bonusApplied = false;
};
