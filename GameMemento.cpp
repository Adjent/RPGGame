#include <utility>

#include "GameMemento.h"
#include "MementoSerializer.h"
#include "Crc32.h"

GameMemento::GameMemento(std::vector<UnitData> units, std::vector<BaseData> bases, MapData map,
    std::vector<NeutralObjectData> objects, GameProgressData progress, int version)
    : unitsData(std::move(units)), baseData(std::move(bases)), mapData(std::move(map)),
    neutralObjectsData(std::move(objects)), gameProgressData(std::move(progress)),
    version(version), checksum(0) {
    checksum = Crc32::calculate(MementoSerializer::serialize(*this));
}
