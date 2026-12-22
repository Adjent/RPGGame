#include <cctype>
#include <stdexcept>

#include "JsonParser.h"

JsonValue JsonParser::parse(const std::string& text) {
    JsonParser parser(text);
    JsonValue value = parser.readValue(0);
    while (parser.position < text.size() && std::isspace(static_cast<unsigned char>(text[parser.position]))) ++parser.position;
    if (parser.position != text.size()) throw std::runtime_error("Extra data after the save body");
    return value;
}

char JsonParser::peek() {
    while (position < text.size() && std::isspace(static_cast<unsigned char>(text[position]))) ++position;
    if (position >= text.size()) throw std::runtime_error("Save body ends unexpectedly");
    return text[position];
}

bool JsonParser::consume(char symbol) {
    if (peek() != symbol) return false;
    ++position;
    return true;
}

void JsonParser::expect(char symbol) {
    if (!consume(symbol)) throw std::runtime_error(std::string("Save body is malformed: expected '") + symbol + "'");
}

JsonValue JsonParser::readValue(int depth) {
    if (depth > MAX_DEPTH) throw std::runtime_error("Save body is nested too deeply");

    if (consume('{')) {
        JsonValue object;
        if (consume('}')) return object;
        do {
            std::string key = readString();
            expect(':');
            object.set(key, readValue(depth + 1));
        } while (consume(','));
        expect('}');
        return object;
    }
    if (consume('[')) {
        JsonValue array = JsonValue::array();
        if (consume(']')) return array;
        do {
            array.push(readValue(depth + 1));
        } while (consume(','));
        expect(']');
        return array;
    }
    if (peek() == '"') return JsonValue(readString());
    if (text.compare(position, 4, "true") == 0) {
        position += 4;
        return JsonValue(true);
    }
    if (text.compare(position, 5, "false") == 0) {
        position += 5;
        return JsonValue(false);
    }
    return JsonValue(readNumber());
}

std::string JsonParser::readString() {
    expect('"');
    std::string result;
    while (position < text.size() && text[position] != '"') {
        char symbol = text[position++];
        if (symbol == '\\') {
            if (position >= text.size()) break;
            symbol = text[position++];
            if (symbol == 'u') {
                if (position + 4 > text.size()) break;
                int code = 0;
                for (int i = 0; i < 4; ++i) {
                    char digit = text[position++];
                    if (!std::isxdigit(static_cast<unsigned char>(digit))) throw std::runtime_error("Bad escape in the save body");
                    code = code * 16 + (std::isdigit(static_cast<unsigned char>(digit)) ? digit - '0' : std::tolower(digit) - 'a' + 10);
                }
                symbol = static_cast<char>(code);
            }
        }
        result += symbol;
    }
    if (position >= text.size()) throw std::runtime_error("Unterminated string in the save body");
    ++position;
    return result;
}

int JsonParser::readNumber() {
    bool negative = consume('-');
    long long value = 0;
    std::size_t start = position;
    while (position < text.size() && std::isdigit(static_cast<unsigned char>(text[position]))) {
        value = value * 10 + (text[position++] - '0');
        if (value > 1000000000LL) throw std::runtime_error("Number in the save body is too large");
    }
    if (start == position) throw std::runtime_error("Save body contains an invalid value");
    return static_cast<int>(negative ? -value : value);
}
