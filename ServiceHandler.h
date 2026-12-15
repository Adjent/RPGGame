#pragma once
#include <vector>

#include "Handler.h"

class GameFacade;
class UnitFactory;

class ServiceHandler : public Handler {
private:
    GameFacade& facade;
    const std::vector<UnitFactory*>& factories;

protected:
    bool canHandle(const std::string& name) const override;
    HandleResult process(const std::vector<std::string>& words) override;
    std::string describe() const override;

public:
    ServiceHandler(GameFacade& facade, const std::vector<UnitFactory*>& factories);
};
