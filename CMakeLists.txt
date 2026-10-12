cmake_minimum_required(VERSION 3.16)
project(MendozaJustinTetris LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(tetris
    "5001 Final/Mendoza-Justin-Tetris-Main.cpp"
)

configure_file(
    "5001 Final/Mendoza-Justin-Tetris-Config.txt"
    "${CMAKE_CURRENT_BINARY_DIR}/Mendoza-Justin-Tetris-Config.txt"
    COPYONLY
)

if(MSVC)
    target_compile_options(tetris PRIVATE /W4)
else()
    target_compile_options(tetris PRIVATE -Wall -Wextra -Wpedantic)
endif()