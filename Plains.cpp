#include "Plains.h"

std::unique_ptr<Terrain> Plains::clone() const {
    return std::make_unique<Plains>(*this);
}

char Plains::getSymbol() const {
    return '.';
}

bool Plains::ignoresArmor() const {
    return false;
}