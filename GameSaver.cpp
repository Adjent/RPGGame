#include <cstdio>
#include <fstream>
#include <iomanip>
#include <stdexcept>

#include "GameSaver.h"
#include "GameEngine.h"
#include "FileValidator.h"
#include "MementoSerializer.h"

void GameSaver::save(const GameEngine& engine, const std::string& filename) const {
    const GameMemento memento = engine.createMemento();
    const std::string temporary = filename + ".tmp";
    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output)throw std::runtime_error("Cannot open file for writing: " + filename);
        output << FileValidator::SIGNATURE << '\n' << memento.getVersion() << '\n' << std::hex << std::setw(8) << std::setfill('0') << memento.getChecksum() << '\n' << MementoSerializer::serialize(memento);
        output.flush();
        if (!output)throw std::runtime_error("Failed to write the save file: " + filename);
    }

    if (!FileValidator::validate(temporary)) {
        std::remove(temporary.c_str());
        throw std::runtime_error("The written file did not pass validation: " + filename);
    }
    if (std::rename(temporary.c_str(), filename.c_str()) == 0)return;

    const std::string backup = filename + ".bak";
    std::remove(backup.c_str());

    if (std::rename(filename.c_str(), backup.c_str()) != 0)
        throw std::runtime_error("Cannot replace the save file: " + filename);
    if (std::rename(temporary.c_str(), filename.c_str()) != 0) {
        if (std::rename(backup.c_str(), filename.c_str()) != 0) {
            throw std::runtime_error("Failed to restore backup save file: " + filename);
        }
        throw std::runtime_error("Cannot replace the save file: " + filename);
    }
    std::remove(backup.c_str());
}