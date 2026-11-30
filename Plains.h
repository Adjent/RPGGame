#pragma once
#include "Terrain.h"

class Plains : public Terrain {
public:
    std::unique_ptr<Terrain> clone() const override;
    char getSymbol() const override;
    bool ignoresArmor() const override;
};