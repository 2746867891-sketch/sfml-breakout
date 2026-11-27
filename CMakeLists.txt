cmake_minimum_required(VERSION 3.16)

project(Breakout VERSION 1.0.0 LANGUAGES CXX)

# ---- C++17 ----
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 单配置生成器（Makefile / Ninja）默认用 Release
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ---- 查找 SFML 2.5+ ----
# Windows：官方预编译包用 -DSFML_DIR=<SFML>/lib/cmake/SFML，或 vcpkg 用 CMAKE_TOOLCHAIN_FILE
# Linux  ：sudo apt install libsfml-dev
# 注意：SFML 3.x 的 API 与 2.x 不兼容，这里固定要求 2.5~2.6
find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

# ---- 可执行文件 ----
add_executable(breakout
    src/main.cpp
    src/Game.cpp
    src/Paddle.cpp
    src/Ball.cpp
    src/Brick.cpp
    src/PowerUp.cpp
)

target_include_directories(breakout PRIVATE src)

# SFML 2.5 官方 CMake 配置导出的是 sfml-graphics 这类目标，
# 部分发行版 / 新版本导出 SFML::Graphics 命名空间形式，这里都兼容。
if(TARGET SFML::Graphics)
    target_link_libraries(breakout PRIVATE SFML::Graphics SFML::Window SFML::System)
elseif(TARGET sfml-graphics)
    target_link_libraries(breakout PRIVATE sfml-graphics sfml-window sfml-system)
else()
    message(FATAL_ERROR "SFML targets not found, please check your SFML installation.")
endif()

if(MSVC)
    # /utf-8：源码含中文注释，保证 MSVC 按 UTF-8 解析
    target_compile_options(breakout PRIVATE /utf-8 /W4)
else()
    target_compile_options(breakout PRIVATE -Wall -Wextra)
endif()

if(WIN32)
    # 避免 windows.h 的 min/max 宏污染 std::min / std::max
    target_compile_definitions(breakout PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

# ---- 动态库版 SFML：把运行库 DLL 拷到 exe 旁边，双击即可运行 ----
if(WIN32 AND TARGET sfml-graphics)
    add_custom_command(TARGET breakout POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:sfml-graphics>
            $<TARGET_FILE:sfml-window>
            $<TARGET_FILE:sfml-system>
            $<TARGET_FILE_DIR:breakout>
        COMMENT "Copying SFML runtime DLLs next to the executable")
endif()
