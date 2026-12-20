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
    virtual std::string getName() const = 0;

    virtual bool disappearsAfterUse() const {
        return true;
    }

    virtual void print(std::ostream& os) const;
};

class HealingObject : public NeutralObject {
public:
    std::string apply(Unit* unit) override;
    std::unique_ptr<NeutralObject> clone() const override;
    std::string getSymbol() const override;
    std::string getName() const override;
};

class TrapObject : public NeutralObject {
public:
    std::string apply(Unit* unit) override;
    std::unique_ptr<NeutralObject> clone() const override;
    std::string getSymbol() const override;
    std::string getName() const override;

    bool disappearsAfterUse() const override {
        return false;
    }
};

class ArmorUpgradeObject : public NeutralObject {
public:
    std::string apply(Unit* unit) override;
    std::unique_ptr<NeutralObject> clone() const override;
    std::string getSymbol() const override;
    std::string getName() const override;
};

class WeaponUpgradeObject : public NeutralObject {
public:
    std::string apply(Unit* unit) override;
    std::unique_ptr<NeutralObject> clone() const override;
    std::string getSymbol() const override;
    std::string getName() const override;
};

std::ostream& operator<<(std::ostream& os, const NeutralObject& object);
