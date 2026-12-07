#pragma once

#include "Building.h"

class Weaponsmith : public Building {
protected:
    void applyBonus() override;
    void removeBonus() override;

public:
    Weaponsmith(Base* base, Unit* unit, bool applyInitialBonus = true);
    ~Weaponsmith() override;
    std::unique_ptr<Building> clone(Base* base, Unit* unit) const override;
};
