#include "Mountains.h"

std::unique_ptr<Terrain> Mountains::clone() const {
    return std::make_unique<Mountains>(*this);
}

char Mountains::getSymbol() const {
    return '^';
}

bool Mountains::ignoresArmor() const {
    return false;
}