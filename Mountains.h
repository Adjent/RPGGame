#pragma once
#include "Terrain.h"

class Mountains : public Terrain {
public:
    std::unique_ptr<Terrain> clone() const override;
    char getSymbol() const override;
    TerrainType getType() const override;
    bool ignoresArmor() const override;
};