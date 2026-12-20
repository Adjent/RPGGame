#pragma once
#include <sstream>
#include <string>

template <typename T>
std::string toText(const T& object) {
    std::ostringstream stream;
    stream << object;
    return stream.str();
}
