#include <ctime>
#include <iomanip>
#include <sstream>

#include "LogEvent.h"

const char* logLevelToString(LogLevel level) {
    switch (level) {
    case LogLevel::Info:
        return "INFO";

    case LogLevel::Warning:
        return "WARNING";

    case LogLevel::Error:
        return "ERROR";

    case LogLevel::Alert:
        return "ALERT";
    }
    return "UNKNOWN";
}

LogEvent::LogEvent(LogLevel level, const std::string& source, const std::string& message)
    : timestamp(getCurrentTimestamp()), level(level), source(source), message(message) {
}

LogEvent::LogEvent(const std::string& timestamp, LogLevel level, const std::string& source, const std::string& message)
    : timestamp(timestamp), level(level), source(source), message(message) {
}

const std::string& LogEvent::getTimestamp() const {
    return timestamp;
}

LogLevel LogEvent::getLevel() const {
    return level;
}

const std::string& LogEvent::getSource() const {
    return source;
}

const std::string& LogEvent::getMessage() const {
    return message;
}

std::string LogEvent::getCurrentTimestamp() {
    std::time_t now = std::time(nullptr);
    std::tm local{};

#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif

    std::ostringstream stream;
    stream << std::put_time(&local, "%Y-%m-%dT%H:%M:%S");
    return stream.str();
}
