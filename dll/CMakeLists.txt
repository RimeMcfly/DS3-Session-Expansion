cmake_minimum_required(VERSION 3.20)
project(ds3_player_limit CXX)
set(CMAKE_CXX_STANDARD 17)
# 必须 x64：cmake -A x64
add_library(ds3_player_limit SHARED
    src/dllmain.cpp
    src/patches.cpp
    src/hooks.cpp)
target_include_directories(ds3_player_limit PRIVATE src)
