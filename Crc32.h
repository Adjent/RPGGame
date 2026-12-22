#pragma once
#include <cstdint>
#include <string>

class Crc32 {
public:
    static std::uint32_t calculate(const std::string& bytes);
};
