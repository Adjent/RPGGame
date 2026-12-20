#pragma once
#include <string>

enum class LogLevel {
    Info,
    Warning,
    Error,
    Alert
};

const char* logLevelToString(LogLevel level);

class LogEvent {
private:
    std::string timestamp;
    LogLevel level;
    std::string source;
    std::string message;

public:
    LogEvent(LogLevel level, const std::string& source, const std::string& message);
    LogEvent(const std::string& timestamp, LogLevel level, const std::string& source, const std::string& message);

    const std::string& getTimestamp() const;
    LogLevel getLevel() const;
    const std::string& getSource() const;
    const std::string& getMessage() const;

    static std::string getCurrentTimestamp();
};
