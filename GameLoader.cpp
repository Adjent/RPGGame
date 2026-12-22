#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>

#include "GameLoader.h"
#include "FileValidator.h"
#include "MementoSerializer.h"

GameMemento GameLoader::load(const std::string& filename) const {
    std::ifstream input(filename, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open file: " + filename);

    if (!FileValidator::isWithinSizeLimit(input))
        throw std::runtime_error("Invalid save file: it is too large or cannot be measured");

    input.seekg(0, std::ios::end);
    std::string bytes(static_cast<std::size_t>(input.tellg()), '\0');
    input.seekg(0);
    input.read(&bytes[0], static_cast<std::streamsize>(bytes.size()));
    if (!input) throw std::runtime_error("Failed to read file: " + filename);
    std::stringstream content(bytes);

    std::string error;
    if (!FileValidator::validate(content, error)) throw std::runtime_error("Invalid save file: " + error);

    content.clear();
    content.seekg(0);
    std::string header;
    for (int i = 0; i < 3; ++i) std::getline(content, header);
    std::string body((std::istreambuf_iterator<char>(content)), std::istreambuf_iterator<char>());

    return MementoSerializer::deserialize(body, GameMemento::CURRENT_VERSION);
}
