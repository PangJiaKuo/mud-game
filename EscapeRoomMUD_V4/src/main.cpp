// main.cpp

#include "Game.h"

#include <exception>
#include <iostream>

int main() {
    system("chcp 65001");

    try {
        Game game;
        game.start();
    }
    catch (const std::exception& e) {
        std::cerr
            << "\n[致命错误] 游戏运行过程中发生异常："
            << e.what()
            << "\n";

        return 1;
    }
    catch (...) {
        std::cerr
            << "\n[致命错误] 游戏运行过程中发生未知异常。\n";

        return 1;
    }

    return 0;
}