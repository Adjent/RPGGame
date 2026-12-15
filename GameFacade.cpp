#include <iostream>
#include <sstream>

#include "GameFacade.h"
#include "GameField.h"
#include "PlayerBase.h"
#include "Unit.h"

GameFacade::GameFacade(GameField& field) : field(field), inputChain(nullptr) {}

void GameFacade::setInputChain(Handler* firstHandler) {
    inputChain = firstHandler;
}

HandleResult GameFacade::processInput(std::string& input) {
    if (inputChain == nullptr) {
        HandleResult result;
        result.message = "The command chain is not set";
        return result;
    }

    return inputChain->handle(input);
}

bool GameFacade::createUnit(Base* base, UnitFactory* factory, int x, int y) {
    return field.getMediator().createUnit(field, base, factory, x, y);
}

bool GameFacade::produceUnit(Base* base, UnitFactory* factory, std::string& message) {
    if (!field.getMediator().produceUnit(field, base, factory)) {
        message = "The base cannot produce a unit (it is destroyed, already has a unit, or has no free cell next to it).";
        return false;
    }
    message = "The base produced a new unit";
    return true;
}

MoveResult GameFacade::moveUnit(Unit* unit, int newX, int newY) {
    return field.getMediator().moveUnit(field, unit, newX, newY);
}

bool GameFacade::attack(Unit* attacker, Unit* target) {
    return field.getMediator().attackUnit(field, attacker, target);
}

bool GameFacade::attack(Unit* attacker, Building* building) {
    return field.getMediator().attackBuilding(field, attacker, building);
}

bool GameFacade::collectResources(Unit* unit, std::string& message) {
    return field.getMediator().collectResource(field, unit, message);
}

int GameFacade::heal(Base* base) {
    return field.getMediator().healAtBase(field, base);
}

bool GameFacade::buildBuilding(BuildingType type, std::string& message) {
    return field.getMediator().buildPlayerBuilding(field, type, message);
}

bool GameFacade::research(BuildingType type, std::string& message) {
    PlayerBase* base = field.getPlayerBase();

    if (!base || base->isDestroyed()) {
        message = "Player base is unavailable.";
        return false;
    }
    if (base->isBuildingResearched(type)) {
        message = "This building has already been researched.";
        return false;
    }
    if (!base->researchBuilding(type)) {
        message = "Not enough resources for this research.";
        return false;
    }
    message = "Research completed! You can now construct this building";
    return true;
}

bool GameFacade::distributeResources(int swamp, int plains, std::string& message) {
    PlayerBase* base = field.getPlayerBase();

    if (!base || base->isDestroyed()) {
        message = "Player base is unavailable.";
        return false;
    }
    if (swamp < 0 || plains < 0 || (swamp == 0 && plains == 0)) {
        message = "Resource amounts must not be negative and at least one must be positive";
        return false;
    }

    base->addSwampResource(swamp);
    base->addPlainsResource(plains);
    message = "Distributed to the base: swamp = " + std::to_string(swamp) + ", plains = " + std::to_string(plains) + ".";
    return true;
}

std::string GameFacade::getStatus() {
    std::ostringstream status;
    Unit* player = field.getPlayerUnit();
    PlayerBase* base = field.getPlayerBase();

    switch (field.getMediator().getGameState(field)) {
    case GameState::Running:
        status << "Game state: running\n";
        break;
    case GameState::Victory:
        status << "Game state: victory\n";
        break;
    case GameState::Defeat:
        status << "Game state: defeat\n";
        break;
    }

    if (player != nullptr && !player->isDead()) {
        status << "Hero: " << player->getType() << " #" << player->getId()
            << " at (" << field.getX(player) << ", " << field.getY(player) << ")"
            << " HP " << player->getHealthValue() << "/" << player->getMaxHealthValue()
            << ", Armor " << player->getArmorValue()
            << ", Attack " << player->getAttackValue()
            << ", Range " << player->getRange() << "\n";
    }
    else {
        status << "Hero: none\n";
    }

    if (base != nullptr) {
        status << "Resources: swamp = " << base->getSwampResources()
            << ", plains = " << base->getPlainsResources() << "\n"
            << "Base heals left: " << (base->hasHealsLeft() ? "yes" : "no") << "\n";

        if (base->isPowerSurgeActive()) {
            status << "Power surge: active, turns remaining = " << base->getPowerSurgeTurns() << "\n";
        }
        else {
            status << "Power surge: inactive\n";
        }
    }

    status << "Units on the field: " << field.getUnitsCount() << "\n"
        << "Buildings on the field: " << field.getBuildings().size();

    return status.str();
}

void GameFacade::generateEnemyBuildings(const std::vector<Base*>& enemyBases) {
    field.getMediator().generateEnemyBuildings(field, enemyBases);
}

void GameFacade::resolveDeaths() {
    field.getMediator().resolveDeaths(field);
}

GameState GameFacade::getGameState() {
    return field.getMediator().getGameState(field);
}

std::vector<AttackTarget> GameFacade::getTargetsInRange(Unit* attacker) {
    return field.getMediator().getTargetsInRange(field, attacker);
}

void GameFacade::printTargets(const std::vector<AttackTarget>& targets) {
    std::cout << "\nTargets in range:\n";
    for (size_t i = 0; i < targets.size(); ++i) {
        std::cout << i + 1 << ". ";

        if (targets[i].unit != nullptr) {
            std::cout << "Unit: ";
            targets[i].unit->printInfo();
        }
        else {
            std::cout << "Building type "
                << buildingTypeToString(targets[i].building->getType())
                << " at ("
                << field.getX(targets[i].building) << ", "
                << field.getY(targets[i].building) << ")\n";
        }
    }
}

void GameFacade::printUnitsInfo() {
    field.printAllUnitsInfo();
}

void GameFacade::printBuildingsInfo() {
    field.printBuildingsInfo();
}

Unit* GameFacade::getPlayerUnit() const {
    return field.getPlayerUnit();
}

PlayerBase* GameFacade::getPlayerBase() const {
    return field.getPlayerBase();
}

int GameFacade::getX(Unit* unit) const {
    return field.getX(unit);
}

int GameFacade::getY(Unit* unit) const {
    return field.getY(unit);
}
