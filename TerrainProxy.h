#pragma once
#include "Terrain.h"
#include <memory>

class TerrainProxy : public Terrain {
private:
    std::unique_ptr<Terrain> realTerrain;
    bool movementAllowed;

public:
    TerrainProxy(std::unique_ptr<Terrain> terrain, bool allowed);

    std::unique_ptr<Terrain> clone() const override;

    char getSymbol() const override;
    bool ignoresArmor() const override;
    bool canEnter() const override;
    TerrainType getType() const override;
    ResourceType getResourceType() const override;
    void setMovementAllowed(bool allowed);
};