#pragma once
#include <cstddef>
#include <iosfwd>
#include <string>

class FileValidator {
public:
    static constexpr const char* SIGNATURE = "GAME_SAVE_V1";
    static const std::size_t MAX_FILE_SIZE = 8 * 1024 * 1024;

    static bool validate(const std::string& filename);
    static bool isWithinSizeLimit(std::istream& input);
    static bool validate(std::istream& input, std::string& error);
    static bool validateSignature(std::istream& input);
    static bool validateVersion(std::istream& input);
    static bool validateChecksum(std::istream& input);
};
