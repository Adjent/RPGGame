#include <cstdio>
#include <stdexcept>

#include "JsonValue.h"

JsonValue JsonValue::array() {
    JsonValue value;
    value.type = Type::Array;
    return value;
}

void JsonValue::require(Type expected) const {
    if (type != expected) throw std::runtime_error("Save data has a field of the wrong type");
}

void JsonValue::set(const std::string& key, const JsonValue& value) {
    require(Type::Object);
    fields[key] = value;
}

void JsonValue::push(const JsonValue& value) {
    require(Type::Array);
    elements.push_back(value);
}

const JsonValue& JsonValue::at(const std::string& key) const {
    require(Type::Object);
    auto it = fields.find(key);
    if (it == fields.end()) throw std::runtime_error("Save data has no field '" + key + "'");
    return it->second;
}

const std::vector<JsonValue>& JsonValue::items() const {
    require(Type::Array);
    return elements;
}

int JsonValue::asInt() const {
    require(Type::Number);
    return number;
}

bool JsonValue::asBool() const {
    require(Type::Boolean);
    return number != 0;
}

const std::string& JsonValue::asString() const {
    require(Type::String);
    return text;
}

std::string JsonValue::quote(const std::string& value) {
    std::string result = "\"";
    for (char symbol : value) {
        if (symbol == '"' || symbol == '\\') {
            result += '\\';
            result += symbol;
        }
        else if (static_cast<unsigned char>(symbol) < 0x20) {
            char code[8];
            std::snprintf(code, sizeof(code), "\\u%04x", symbol);
            result += code;
        }
        else result += symbol;
    }
    return result + "\"";
}

std::string JsonValue::dump() const {
    switch (type) {
    case Type::Number: return std::to_string(number);
    case Type::Boolean: return number ? "true" : "false";
    case Type::String: return quote(text);
    case Type::Array: {
        std::string result = "[";
        for (const JsonValue& element : elements) {
            if (result.size() > 1) result += ',';
            result += element.dump();
        }
        return result + "]";
    }
    case Type::Object: {
        std::string result = "{";
        for (const auto& field : fields) {
            if (result.size() > 1) result += ',';
            result += quote(field.first) + ":" + field.second.dump();
        }
        return result + "}";
    }
    }
    return "";
}
