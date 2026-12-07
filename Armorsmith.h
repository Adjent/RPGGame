#pragma once

#include "Building.h"

class Armorsmith : public Building {
protected:
    void applyBonus() override;
    void removeBonus() override;

public:
    Armorsmith(Base* base, Unit* unit, bool applyInitialBonus = true);
    ~Armorsmith() override;
    std::unique_ptr<Building> clone(Base* base, Unit* unit) const override;
};
