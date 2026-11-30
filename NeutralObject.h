#pragma once
#include <memory>
#include <string>

class Unit;

class NeutralObject {
public:
    virtual ~NeutralObject() = default;

    virtual std::string apply(Unit* unit) = 0;
    virtual std::unique_ptr<NeutralObject> clone() const = 0;
    virtual std::string getSymbol() const = 0;

    virtual bool disappearsAfterUse() const {
        return true;
    }
};

class HealingObject : public NeutralObject {
public:
    std::string apply(Unit* unit) override;
    std::unique_ptr<NeutralObject> clone() const override;
    std::string getSymbol() const override;
};

class TrapObject : public NeutralObject {
public:
    std::string apply(Unit* unit) override;
    std::unique_ptr<NeutralObject> clone() const override;
    std::string getSymbol() const override;

    bool disappearsAfterUse() const override {
        return false;
    }
};

class ArmorUpgradeObject : public NeutralObject {
public:
    std::string apply(Unit* unit) override;
    std::unique_ptr<NeutralObject> clone() const override;
    std::string getSymbol() const override;
};

class WeaponUpgradeObject : public NeutralObject {
public:
    std::string apply(Unit* unit) override;
    std::unique_ptr<NeutralObject> clone() const override;
    std::string getSymbol() const override;
};
