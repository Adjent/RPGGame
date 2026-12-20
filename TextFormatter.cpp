#include <sstream>

#include "TextFormatter.h"

std::string TextFormatter::format(const LogEvent& event) const {
    std::string time = event.getTimestamp();
    size_t separator = time.find('T');
    if (separator != std::string::npos) time[separator] = ' ';

    std::ostringstream line;
    line << "[" << time << "] " << "[" << logLevelToString(event.getLevel()) << "] " << "[" << event.getSource() << "] " << event.getMessage();
    return line.str();
}

std::string TextFormatter::getName() const {
    return "text";
}

std::string TextFormatter::getExtension() const {
    return "txt";
}
