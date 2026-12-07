#pragma once

#include "Building.h"

class Hospital : public Building {
protected:
    void applyBonus() override;
    void removeBonus() override;

public:
    Hospital(Base* base, Unit* unit, bool applyInitialBonus = true);
    ~Hospital() override;
    std::unique_ptr<Building> clone(Base* base, Unit* unit) const override;
};
