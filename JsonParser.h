#pragma once
#include <cstddef>
#include <string>

#include "JsonValue.h"

class JsonParser {
public:
    static JsonValue parse(const std::string& text);

private:
    const std::string& text;
    std::size_t position = 0;
    static const int MAX_DEPTH = 16;

    JsonParser(const std::string& text) : text(text) {}
    JsonValue readValue(int depth);
    std::string readString();
    int readNumber();
    char peek();
    bool consume(char symbol);
    void expect(char symbol);
};
