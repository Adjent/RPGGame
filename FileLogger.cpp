#include <stdexcept>

#include "FileLogger.h"

bool FileLogger::hasExtension(const std::string& name) {
    size_t slash = name.find_last_of("/\\");
    size_t dot = name.find_last_of('.');
    return dot != std::string::npos && dot > 0 && (slash == std::string::npos || dot > slash + 1);
}

FileLogger::FileLogger(const std::string& name, std::shared_ptr<ILogFormatter> formatter)
    : basePath(name), followsFormat(!hasExtension(name)) {
    FormattedLogger::setFormatter(formatter);
    extension = formatter != nullptr ? formatter->getExtension() : "txt";
    path = followsFormat ? basePath + "." + extension : basePath;

    file.open(path, std::ios::out | std::ios::app);
    if (!file.is_open()) throw std::runtime_error("Cannot open log file '" + path + "'");
}

FileLogger::~FileLogger() {
    if (file.is_open()) file.close();
}

void FileLogger::setFormatter(std::shared_ptr<ILogFormatter> newFormatter) {
    if (newFormatter == nullptr) return;

    std::string newExtension = newFormatter->getExtension();

    if (followsFormat && newExtension != extension) {
        std::string newPath = basePath + "." + newExtension;
        std::ofstream next(newPath, std::ios::out | std::ios::app);
        if (!next.is_open()) throw std::runtime_error("Cannot open log file '" + newPath + "'. The log stays in '" + path + "'");

        file.close();
        file = std::move(next);
        path = newPath;
        extension = newExtension;
    }
    FormattedLogger::setFormatter(newFormatter);
}

bool FileLogger::clear() {
    std::ofstream next(path, std::ios::out | std::ios::trunc);
    if (!next.is_open()) throw std::runtime_error("Cannot clear log file '" + path + "'");
    file.close();
    file = std::move(next);
    return true;
}

void FileLogger::write(const std::string& line) {
    file << line << '\n';
    file.flush();
    if (!file) throw std::runtime_error("Cannot write to log file '" + path + "'");
}

std::string FileLogger::getName() const {
    return "file " + path;
}
