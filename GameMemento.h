#pragma once
#include <cstdint>
#include <vector>

#include "UnitData.h"
#include "BaseData.h"
#include "MapData.h"
#include "NeutralObjectData.h"
#include "GameProgressData.h"

class GameMemento {
private:
    std::vector<UnitData> unitsData;
    std::vector<BaseData> baseData;
    MapData mapData;
    std::vector<NeutralObjectData> neutralObjectsData;
    GameProgressData gameProgressData;
    int version;
    std::uint32_t checksum;

public:
    static const int CURRENT_VERSION = 1;

    GameMemento(std::vector<UnitData> units, std::vector<BaseData> bases, MapData map, std::vector<NeutralObjectData> objects, GameProgressData progress, int version = CURRENT_VERSION);

    const std::vector<UnitData>& getUnitsData() const { return unitsData; }
    const std::vector<BaseData>& getBaseData() const { return baseData; }
    const MapData& getMapData() const { return mapData; }
    const std::vector<NeutralObjectData>& getNeutralObjectsData() const { return neutralObjectsData; }
    const GameProgressData& getGameProgressData() const { return gameProgressData; }
    int getVersion() const { return version; }
    std::uint32_t getChecksum() const { return checksum; }
};
