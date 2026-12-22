#pragma once
#include <memory>
#include "Unit.h"

class UnitFactory {
protected:
    virtual std::unique_ptr<Unit> createRaw(int newId) const = 0;

private:
    static int& nextId() {
        static int value = 1;
        return value;
    }

public:
    virtual ~UnitFactory() = default;

    static int peekNextId() { return nextId(); }
    static void setNextId(int value) { nextId() = value; }

    std::unique_ptr<Unit> create() const {
        return createRaw(nextId()++);
    }
};