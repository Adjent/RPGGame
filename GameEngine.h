#pragma once

#include "GameMemento.h"

class GameField;

class GameEngine {
private:
    GameField& field;
    int turnNumber = 1;

public:
    GameEngine(GameField& field);

    GameMemento createMemento() const;
    void restore(const GameMemento& memento);

    int getTurnNumber() const { return turnNumber; }
    void finishTurn() { ++turnNumber; }
};
