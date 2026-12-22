#include <cctype>
#include <fstream>
#include <istream>
#include <iterator>

#include "FileValidator.h"
#include "GameMemento.h"
#include "Crc32.h"

bool FileValidator::validate(const std::string& filename) {
    std::ifstream input(filename, std::ios::binary);
    std::string error;
    return input.is_open() && validate(input, error);
}

bool FileValidator::isWithinSizeLimit(std::istream& input) {
    const std::istream::pos_type start = input.tellg();
    input.seekg(0, std::ios::end);
    const std::istream::pos_type end = input.tellg();
    input.seekg(start);
    return input && start >= 0 && end >= start && static_cast<std::size_t>(end - start) <= MAX_FILE_SIZE;
}

bool FileValidator::validate(std::istream& input, std::string& error) {
    if (!isWithinSizeLimit(input)) error = "the file is too large or cannot be measured";
    else if (!validateSignature(input)) error = "wrong file signature (not a game save)";
    else if (!validateVersion(input)) error = "unsupported format version";
    else if (!validateChecksum(input)) error = "checksum mismatch, the file is corrupted";
    else return true;
    return false;
}

bool FileValidator::validateSignature(std::istream& input) {
    std::string line;
    return std::getline(input, line) && line == SIGNATURE;
}

bool FileValidator::validateVersion(std::istream& input) {
    std::string line;
    return std::getline(input, line) && line == std::to_string(GameMemento::CURRENT_VERSION);
}

bool FileValidator::validateChecksum(std::istream& input) {
    std::string line;
    if (!std::getline(input, line) || line.size() != 8) return false;
    for (char symbol : line) {
        if (!std::isxdigit(static_cast<unsigned char>(symbol))) return false;
    }
    if (!isWithinSizeLimit(input)) return false;
    std::string body((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    if (input.bad()) return false;
    return Crc32::calculate(body) == static_cast<std::uint32_t>(std::stoul(line, nullptr, 16));
}
