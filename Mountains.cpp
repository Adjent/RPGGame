#include "Mountains.h"

std::unique_ptr<Terrain> Mountains::clone() const {
    return std::make_unique<Mountains>(*this);
}

char Mountains::getSymbol() const {
    return '^';
}

TerrainType Mountains::getType() const {
    return TerrainType::Mountains;
}

bool Mountains::ignoresArmor() const {
    return false;
}