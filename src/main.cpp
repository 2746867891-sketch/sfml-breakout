// ============================================================
// Breakout / 打砖块  程序入口
// 编译：cmake -B build && cmake --build build
// 依赖：SFML 2.5+（graphics / window / system）
// ============================================================

#include <cstdlib>
#include <exception>
#include <iostream>

#include "Game.h"

int main() {
    try {
        Game game;   // 构造窗口、加载字体、初始化第一关
        game.run();  // 进入主循环，直到窗口关闭
    } catch (const std::exception& error) {
        std::cerr << "[Breakout] fatal error: " << error.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
