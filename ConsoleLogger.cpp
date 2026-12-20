#include "ConsoleLogger.h"

ConsoleLogger::ConsoleLogger(std::ostream& out) : out(out) {}

void ConsoleLogger::write(const std::string& line) {
    out << line << '\n';
}

std::string ConsoleLogger::getName() const {
    return "console";
}

bool ConsoleLogger::writesToConsole() const {
    return true;
}
