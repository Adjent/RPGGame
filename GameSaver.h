#pragma once
#include <string>

class GameEngine;

class GameSaver {
public:
    void save(const GameEngine& engine, const std::string& filename) const;
};
