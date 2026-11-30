#pragma once
#include <memory>

class Terrain {
public:
    virtual ~Terrain() = default;

    virtual std::unique_ptr<Terrain> clone() const = 0;
    virtual char getSymbol() const = 0;
    virtual bool ignoresArmor() const = 0;

    virtual bool canEnter() const {
        return true;
    }
};