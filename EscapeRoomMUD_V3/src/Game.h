// Game.h
#ifndef GAME_H
#define GAME_H

#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "Player.h"
#include "Room.h"

class Game {
private:
    // =========================
    // 游戏世界
    // =========================
    std::unordered_map<std::string, std::shared_ptr<Room>> rooms;
    std::unique_ptr<Player> player;

    // =========================
    // 游戏状态
    // =========================
    bool isRunning;
    bool isEscaped;
    bool isPurified;
    bool waterDrained;
    bool gearInstalled;
    bool altarOpened;

    std::unordered_set<std::string> visitedRooms;

    // =========================
    // 配方与检查点关联
    // =========================
    using RecipeKey =
        std::pair<std::string, std::string>;

    std::unordered_map<
        RecipeKey,
        std::shared_ptr<Item>,
        RecipeHasher
    > craftingRecipes;

    std::unordered_map<
        std::string,
        std::vector<std::string>
    > itemInspectableLinks;

    // =========================
    // 初始化
    // =========================
    void initMap();
    void initRecipes();

    // =========================
    // 指令处理
    // =========================
    void processCommand(const std::string& input);

    void handleGo(const std::string& direction);
    void handleTake(const std::string& itemInput);
    void handleInspect(const std::string& target);
    void handleUse(const std::string& itemInput);
    void handleCombine(
        const std::string& item1Input,
        const std::string& item2Input
    );
    void handleRead(const std::string& itemInput);
    void handleInputCode(const std::string& code);

    // =========================
    // 世界状态同步
    // =========================
    void updateInspectablesAfterItemTaken(
        const std::string& itemId,
        const std::string& roomId
    );

    // =========================
    // 存档系统
    // =========================
    void saveGame(const std::string& filename);
    void loadGame(const std::string& filename);

    // =========================
    // UI
    // =========================
    void displayMap() const;
    void clearScreen() const;

public:
    Game();

    void start();
};

#endif // GAME_H