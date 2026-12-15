#include "Plains.h"

std::unique_ptr<Terrain> Plains::clone() const {
    return std::make_unique<Plains>(*this);
}

char Plains::getSymbol() const {
    return '.';
}

TerrainType Plains::getType() const{
    return TerrainType::Plains;
}

bool Plains::ignoresArmor() const {
    return false;
}

ResourceType Plains::getResourceType() const {
    return ResourceType::Plains;
}