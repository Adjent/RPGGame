#include "Swamp.h"

std::unique_ptr<Terrain> Swamp::clone() const {
    return std::make_unique<Swamp>(*this);
}

char Swamp::getSymbol() const {
    return '~';
}

TerrainType Swamp::getType() const{
    return TerrainType::Swamp;
}

bool Swamp::ignoresArmor() const {
    return true;
}

ResourceType Swamp::getResourceType() const {
    return ResourceType::Swamp;
}
