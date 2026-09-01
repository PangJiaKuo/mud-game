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
            << "\n[致命错误] 程序发生异常："
            << e.what()
            << "\n";

        return 1;
    }
    catch (...) {
        std::cerr
            << "\n[致命错误] 程序发生未知异常。\n";

        return 1;
    }

    system("pause");

    return 0;
}