cmake_minimum_required(VERSION 3.16)
project(Tetris LANGUAGES CXX)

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

if(MSVC)
  set(TETRIS_WARNING_FLAGS /W4)
else()
  set(TETRIS_WARNING_FLAGS -Wall -Wextra)
endif()

add_library(TetrisCore STATIC "5001 Final/Mendoza-Justin-Tetris-Config.cpp"
  "5001 Final/Mendoza-Justin-Tetris-State.cpp"
  "5001 Final/Mendoza-Justin-Tetris-Results.cpp"
  "5001 Final/Mendoza-Justin-Tetris-UI.cpp"
)
target_link_libraries(TetrisCore PUBLIC ftxui::component ftxui::dom ftxui::screen)
target_compile_options(TetrisCore PRIVATE ${TETRIS_WARNING_FLAGS})

add_executable(Tetris "5001 Final/Mendoza-Justin-Tetris-Main.cpp")
target_link_libraries(Tetris PRIVATE TetrisCore)
target_compile_options(Tetris PRIVATE ${TETRIS_WARNING_FLAGS})

target_compile_definitions(Tetris PRIVATE TETRIS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/5001 Final")

option(TETRIS_BUILD_TESTS "Build Tetris regression tests" OFF)
if(TETRIS_BUILD_TESTS)
  enable_testing()
  add_executable(TetrisTests "5001 Final/Mendoza-Justin-Tetris-Tests.cpp")
  target_link_libraries(TetrisTests PRIVATE TetrisCore)
  target_compile_options(TetrisTests PRIVATE ${TETRIS_WARNING_FLAGS})
  add_test(NAME TetrisTests COMMAND TetrisTests)
endif()
