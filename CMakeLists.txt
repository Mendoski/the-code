cmake_minimum_required(VERSION 3.16)
project(GameOfLife LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
  ftxui
  GIT_REPOSITORY https://github.com/ArthurSonzogni/ftxui.git
  GIT_TAG        v7.0.3
)

FetchContent_MakeAvailable(ftxui)

add_executable(GameOfLife 5001/GameOfLife.cpp)

target_link_libraries(GameOfLife PRIVATE ftxui::ftxui)