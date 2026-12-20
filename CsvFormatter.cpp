#include <sstream>

#include "CsvFormatter.h"

std::string CsvFormatter::clean(const std::string& field) {
    std::string result;
    bool hasQuote = false;

    for (char symbol : field) {
        if (symbol == ';' || symbol == '\n' || symbol == '\r') {
            result += ' ';
        }
        else {
            if (symbol == '"') {
                hasQuote = true;
                result += '"';
            }
            result += symbol;
        }
    }
    return hasQuote ? "\"" + result + "\"" : result;
}

std::string CsvFormatter::format(const LogEvent& event) const {
    std::string time = event.getTimestamp();
    size_t separator = time.find('T');
    if (separator != std::string::npos) time[separator] = ' ';

    std::ostringstream line;
    line << clean(time) << ";" << logLevelToString(event.getLevel()) << ";" << clean(event.getSource()) << ";" << clean(event.getMessage());
    return line.str();
}

std::string CsvFormatter::getName() const {
    return "csv";
}

std::string CsvFormatter::getExtension() const {
    return "csv";
}
