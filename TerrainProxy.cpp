#include "TerrainProxy.h"

TerrainProxy::TerrainProxy(std::unique_ptr<Terrain> terrain, bool allowed) : realTerrain(std::move(terrain)), movementAllowed(allowed) {}

std::unique_ptr<Terrain> TerrainProxy::clone() const {
    return std::make_unique<TerrainProxy>(
        realTerrain->clone(),
        movementAllowed
    );
}

char TerrainProxy::getSymbol() const {
    return realTerrain->getSymbol();
}

bool TerrainProxy::ignoresArmor() const {
    return realTerrain->ignoresArmor();
}

bool TerrainProxy::canEnter() const {
    return movementAllowed;
}

void TerrainProxy::setMovementAllowed(bool allowed) {
    movementAllowed = allowed;
}

TerrainType TerrainProxy::getType() const {
    return realTerrain->getType();
}

ResourceType TerrainProxy::getResourceType() const {
    return realTerrain->getResourceType();
}


