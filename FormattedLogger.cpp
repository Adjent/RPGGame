#include "FormattedLogger.h"
#include "TextFormatter.h"

FormattedLogger::FormattedLogger() : formatter(std::make_shared<TextFormatter>()) {}

void FormattedLogger::log(const LogEvent& event) {
    write(formatter->format(event));
}

void FormattedLogger::setFormatter(std::shared_ptr<ILogFormatter> newFormatter) {
    if (newFormatter != nullptr) formatter = std::move(newFormatter);
}
