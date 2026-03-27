cmake_minimum_required(VERSION 3.20)
project(BeFools VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 소스 파일 목록
set(SOURCES
    src/main.cpp
    src/core/ScoreCalculator.cpp
    src/core/RoundManager.cpp
)

add_executable(BeFools ${SOURCES})
target_include_directories(BeFools PRIVATE src)
