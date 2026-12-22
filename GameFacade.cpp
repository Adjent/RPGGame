#include <iostream>
#include <sstream>

#include "GameFacade.h"
#include "GameField.h"
#include "PlayerBase.h"
#include "Unit.h"
#include "LogUtils.h"
#include "GameSaver.h"
#include "GameLoader.h"

GameFacade::GameFacade(GameField& field, std::shared_ptr<LoggingProxy> logger) : field(field), inputChain(nullptr), logger(std::move(logger)), engine(field) {
    if (this->logger == nullptr) this->logger = std::make_shared<LoggingProxy>();
    field.getMediator().setLogger(this->logger);
}
void GameFacade::setInputChain(Handler* firstHandler) {
    inputChain = firstHandler;
}

HandleResult GameFacade::processInput(std::string& input) {
    if (inputChain != nullptr && inputChain->shouldLog(input)) logger->record(LogLevel::Info, "USER", input);

    if (inputChain == nullptr) {
        HandleResult result;
        result.message = "The command chain is not set";
        logger->record(LogLevel::Warning, "USER", result.message);
        return result;
    }

    HandleResult result = inputChain->handle(input);
    if (!result.handled) logger->record(LogLevel::Warning, "USER", result.message);
    return result;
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
    bool collected = field.getMediator().collectResource(field, unit, message);
    if (unit != nullptr) logger->record(collected ? LogLevel::Info : LogLevel::Warning, "UNIT", toText(*unit) + (collected ? " gathers: " : " cannot gather: ") + message);
    return collected;
}

int GameFacade::heal(Base* base) {
    return field.getMediator().healAtBase(field, base);
}

bool GameFacade::buildBuilding(BuildingType type, std::string& message) {
    bool built = field.getMediator().buildPlayerBuilding(field, type, message);
    if (!built) logger->record(LogLevel::Warning, "BASE", message);
    return built;
}

bool GameFacade::research(BuildingType type, std::string& message) {
    PlayerBase* base = field.getPlayerBase();
    if (!base || base->isDestroyed()) {
        message = "Player base is unavailable.";
        logger->record(LogLevel::Warning, "BASE", message);
        return false;
    }
    if (base->isBuildingResearched(type)) {
        message = "This building has already been researched.";
        logger->record(LogLevel::Warning, "BASE", toText(*base) + ": " + message);
        return false;
    }
    if (!base->researchBuilding(type)) {
        message = "Not enough resources for this research.";
        logger->record(LogLevel::Warning, "BASE", toText(*base) + ": " + message);
        return false;
    }
    message = "Research completed! You can now construct this building";
    logger->record(LogLevel::Info, "BASE", toText(*base) + " researched " + buildingTypeToString(type));
    return true;
}

bool GameFacade::distributeResources(int swamp, int plains, std::string& message) {
    PlayerBase* base = field.getPlayerBase();

    if (!base || base->isDestroyed()) {
        message = "Player base is unavailable.";
        logger->record(LogLevel::Warning, "BASE", message);
        return false;
    }
    if (swamp < 0 || plains < 0 || (swamp == 0 && plains == 0)) {
        message = "Resource amounts must not be negative and at least one must be positive";
        logger->record(LogLevel::Warning, "BASE", message);
        return false;
    }

    base->addSwampResource(swamp);
    base->addPlainsResource(plains);
    message = "Distributed to the base: swamp = " + std::to_string(swamp) + ", plains = " + std::to_string(plains) + ".";
    logger->record(LogLevel::Info, "BASE", toText(*base) + ": " + message);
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

bool GameFacade::setLogger(const std::string& type, const std::string& argument, std::string& message) {
    return logger->setLoggerFromString(type, argument, message);
}

bool GameFacade::setLogFormat(const std::string& type, std::string& message) {
    return logger->setFormatterFromString(type, message);
}

std::shared_ptr<ILogger> GameFacade::getLogger() const {
    return logger;
}

bool GameFacade::clearLog(std::string& message) {
    return logger->clearLog(message);
}

bool GameFacade::isLoggingToConsole() const {
    return logger->writesToConsole();
}

bool GameFacade::saveGame(const std::string& filename, std::string& message) {
    try {
        GameSaver().save(engine, filename);
    }
    catch (const std::exception& error) {
        message = std::string("Save failed. ") + error.what();
        logger->record(LogLevel::Error, "SAVE", message);
        return false;
    }
    message = "Game saved to " + filename;
    logger->record(LogLevel::Info, "SAVE", message);
    return true;
}

bool GameFacade::loadGame(const std::string& filename, std::string& message) {
    try {
        engine.restore(GameLoader().load(filename));
    }
    catch (const std::exception& error) {
        message = std::string("Load failed. ") + error.what();
        logger->record(LogLevel::Error, "LOAD", message);
        return false;
    }
    gameLoaded = true;
    message = "Game loaded from " + filename;
    logger->record(LogLevel::Info, "LOAD", message);
    return true;
}

bool GameFacade::takeLoadedFlag() {
    const bool result = gameLoaded;
    gameLoaded = false;
    return result;
}
