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

    // ========================================================
    // 游戏世界
    // ========================================================

    std::unordered_map<
        std::string,
        std::shared_ptr<Room>
    > rooms;

    std::unique_ptr<Player> player;


    // ========================================================
    // 游戏运行状态
    // ========================================================

    bool isRunning;
    bool isEscaped;


    // ========================================================
    // 关卡状态
    // ========================================================

    bool isPurified;
    bool waterDrained;
    bool gearInstalled;
    bool altarOpened;


    // ========================================================
    // 探索记录
    // ========================================================

    std::unordered_set<
        std::string
    > visitedRooms;


    // ========================================================
    // 合成系统
    // ========================================================

    using RecipeKey =
        std::pair<
            std::string,
            std::string
        >;


    std::unordered_map<
        RecipeKey,
        std::shared_ptr<Item>,
        RecipeHasher
    > craftingRecipes;


    // ========================================================
    // 动态调查对象
    // ========================================================

    std::unordered_map<
        std::string,
        std::vector<std::string>
    > itemInspectableLinks;


    // ========================================================
    // 初始化
    // ========================================================

    void initMap();

    void initRecipes();


    // ========================================================
    // 指令
    // ========================================================

    void processCommand(
        const std::string& input
    );


    void handleGo(
        const std::string& direction
    );


    void handleTake(
        const std::string& itemInput
    );


    void handleInspect(
        const std::string& target
    );


    void handleUse(
        const std::string& itemInput,
        const std::string& targetInput = ""
    );


    void handleCombine(
        const std::string& item1Input,
        const std::string& item2Input
    );


    void handleRead(
        const std::string& itemInput
    );


    void handleInputCode(
        const std::string& code
    );


    // ========================================================
    // 状态同步
    // ========================================================

    void updateInspectablesAfterItemTaken(
        const std::string& itemId,
        const std::string& roomId
    );


    // ========================================================
    // 存档
    // ========================================================

    void saveGame(
        const std::string& filename
    );


    void loadGame(
        const std::string& filename
    );


    // ========================================================
    // UI
    // ========================================================

    void displayMap() const;

    void clearScreen() const;


public:

    Game();

    void start();
};

#endif // GAME_H