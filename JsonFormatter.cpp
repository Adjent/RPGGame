#include <cstdio>
#include <sstream>

#include "JsonFormatter.h"

std::string JsonFormatter::escape(const std::string& text) {
    std::string result;

    for (char symbol : text) {
        switch (symbol) {
        case '"':
            result += "\\\"";
            break;

        case '\\':
            result += "\\\\";
            break;

        case '\n':
            result += "\\n";
            break;

        case '\r':
            result += "\\r";
            break;

        case '\t':
            result += "\\t";
            break;

        default:
            if (static_cast<unsigned char>(symbol) < 0x20) {
                char code[8];
                std::snprintf(code, sizeof(code), "\\u%04x", static_cast<unsigned char>(symbol));
                result += code;
            }
            else {
                result += symbol;
            }
        }
    }
    return result;
}

std::string JsonFormatter::format(const LogEvent& event) const {
    std::ostringstream line;
    line << "{\"timestamp\": \"" << escape(event.getTimestamp()) << "\", " << "\"level\": \"" << logLevelToString(event.getLevel()) << "\", " << "\"source\": \"" << escape(event.getSource()) << "\", " << "\"message\": \"" << escape(event.getMessage()) << "\"}";
    return line.str();
}

std::string JsonFormatter::getName() const {
    return "json";
}

std::string JsonFormatter::getExtension() const {
    return "json";
}
