#pragma once
#include <map>
#include <string>
#include <vector>

class JsonValue {
public:
    enum class Type { Number, Boolean, String, Array, Object };

    JsonValue() : type(Type::Object) {}
    JsonValue(int value) : type(Type::Number), number(value) {}
    JsonValue(bool value) : type(Type::Boolean), number(value ? 1 : 0) {}
    JsonValue(const std::string& value) : type(Type::String), text(value) {}
    JsonValue(const char* value) : type(Type::String), text(value) {}
    static JsonValue array();

    void set(const std::string& key, const JsonValue& value);
    void push(const JsonValue& value);

    const JsonValue& at(const std::string& key) const;
    const std::vector<JsonValue>& items() const;
    int asInt() const;
    bool asBool() const;
    const std::string& asString() const;

    std::string dump() const;

private:
    Type type;
    int number = 0;
    std::string text;
    std::vector<JsonValue> elements;
    std::map<std::string, JsonValue> fields;

    void require(Type expected) const;
    static std::string quote(const std::string& value);
};
