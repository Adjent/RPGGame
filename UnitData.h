#pragma once
#include <string>

struct UnitData {
    int id = 0;
    std::string type;
    int health = 0;
    int maxHealth = 0;
    int attack = 0;
    int armor = 0;
    int x = 0;
    int y = 0;
    std::string currentOrder = "none";
    int actionPoints = 0;
    bool cursed = false;
    bool bleeding = false;
    bool inSwamp = false;
};
