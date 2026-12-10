cmake_minimum_required(VERSION 3.20)

project(SudokuVision LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(sudoku-vision
    src/main.cpp
    src/core/board.cpp
)

enable_testing()

add_executable(board-tests
    tests/test_board.cpp
    src/core/board.cpp
)

target_include_directories(board-tests PRIVATE
    src/core
)

add_test(
    NAME BoardTests
    COMMAND board-tests
)