#ifndef GAME_H
#define GAME_H

#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <string>
#include "Room.h"
#include "Player.h"

class Game {
private:
    std::unordered_map<std::string, std::shared_ptr<Room>> rooms;
    std::unique_ptr<Player> player;
    bool isRunning;
    bool isEscaped;
    bool isPurified;
    bool waterDrained;
    bool gearInstalled;
    bool altarOpened;
    std::unordered_set<std::string> visitedRooms;

    std::unordered_map<std::pair<std::string, std::string>, std::shared_ptr<Item>, RecipeHasher> craftingRecipes;

    void initMap();
    void initRecipes();
    void processCommand(const std::string& input);

    void handleGo(const std::string& direction);
    void handleTake(const std::string& itemId);
    void handleInspect(const std::string& target);
    void handleUse(const std::string& itemId);
    void handleCombine(const std::string& item1Id, const std::string& item2Id);
    void handleRead(const std::string& itemId);
    void handleInputCode(const std::string& code);

    void saveGame(const std::string& filename);
    void loadGame(const std::string& filename);

    void displayMap() const;
    void clearScreen() const;

public:
    Game();
    void start();
};

#endif // GAME_H