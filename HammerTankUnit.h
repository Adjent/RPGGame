#pragma once
#include "TankUnit.h"

class Hammer : public Tank {
public:
    Hammer(int id);
    Hammer(const Hammer& other) = default;
    void onHit(Unit* target, bool ignoredArmor) override;
    std::string getType() const override;
    char getSymbol() const override;
    std::unique_ptr<Unit> clone() const override;
};