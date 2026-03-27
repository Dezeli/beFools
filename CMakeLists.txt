cmake_minimum_required(VERSION 3.20)
project(BeFools VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(raylib REQUIRED)

set(SOURCES
    src/main.cpp
    src/App.cpp
    src/GameController.cpp
    src/core/ScoreCalculator.cpp
    src/core/RoundManager.cpp
    src/ui/KFont.cpp
    src/ui/LobbyScreen.cpp
    src/ui/GameScreen.cpp
    src/net/LocalNetwork.cpp
)

add_executable(BeFools ${SOURCES})
target_include_directories(BeFools PRIVATE src)
target_link_libraries(BeFools raylib ws2_32)
target_compile_options(BeFools PRIVATE -finput-charset=UTF-8 -fexec-charset=UTF-8)
