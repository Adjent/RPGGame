#pragma once
#include <fstream>
#include <string>

#include "FormattedLogger.h"

class FileLogger : public FormattedLogger {
private:
    std::string basePath;
    bool followsFormat;
    std::string extension;
    std::string path;
    std::ofstream file;

    static bool hasExtension(const std::string& name);

protected:
    void write(const std::string& line) override;

public:
    FileLogger(const std::string& name, std::shared_ptr<ILogFormatter> formatter = nullptr);
    ~FileLogger() override;

    FileLogger(const FileLogger&) = delete;
    FileLogger& operator=(const FileLogger&) = delete;

    void setFormatter(std::shared_ptr<ILogFormatter> newFormatter) override;
    bool clear() override;

    std::string getName() const override;
};
