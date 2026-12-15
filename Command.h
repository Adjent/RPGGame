#pragma once
#include <string>

class Command {
public:
    virtual ~Command() = default;
    virtual bool execute() = 0;
    virtual std::string getMessage() const = 0;
};
