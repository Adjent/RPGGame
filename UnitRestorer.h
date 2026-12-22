#pragma once
#include <memory>

#include "UnitData.h"
#include "Unit.h"

class UnitRestorer {
public:
    static std::unique_ptr<Unit> restore(const UnitData& data);

private:
    static std::unique_ptr<Unit> create(const std::string& type, int id);
};
