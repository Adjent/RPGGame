#pragma once
#include <string>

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
};