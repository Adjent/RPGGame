#pragma once
#include <string>

class Building;

enum class ActionType {
    Attack,
    AttackBuilding,
    Move,
    Wait
};

struct ActionResult {
    ActionType type = ActionType::Wait;
    std::string direction;
    bool success = false;
    std::string message;
    Building* building = nullptr;
};
