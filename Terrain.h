#pragma once
#include <memory>
#include <string>

#include "PlayerBase.h"

class PlayerBase;

enum class TerrainType {
    Plains,
    Swamp,
    Mountains
};

enum class ResourceType {
    None,
    Swamp,
    Plains
};

class Terrain {
public:
    virtual ~Terrain() = default;

    virtual std::unique_ptr<Terrain> clone() const = 0;
    virtual TerrainType getType() const = 0;
    virtual char getSymbol() const = 0;
    virtual bool ignoresArmor() const = 0;
    virtual ResourceType getResourceType() const {
        return ResourceType::None;
    }
    virtual bool canEnter() const {
        return true;
    }
};