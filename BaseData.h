#pragma once
#include <string>
#include <vector>

#include "BuildingData.h"

struct BaseData {
    int id = 0;
    std::string name;
    int color = 0;
    int x = 0;
    int y = 0;
    bool player = false;
    bool destroyed = false;
    int unitId = 0;
    int maxUnits = 1;
    int currentUnits = 0;
    int healsUsed = 0;
    bool healedThisVisit = false;
    int powerSurgeTurns = 0;
    int swampResources = 0;
    int plainsResources = 0;
    std::vector<std::string> researched;
    std::vector<BuildingData> buildings;
};
