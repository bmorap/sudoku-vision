
cmake_minimum_required(VERSION 3.20)

project(SudokuVision LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --------------------------------------------------
# Main application
# --------------------------------------------------

add_executable(sudoku-vision
    src/main.cpp
    src/core/board.cpp
    src/core/solver.cpp
    src/core/game.cpp
)

# --------------------------------------------------
# Testing
# --------------------------------------------------

enable_testing()

# --------------------------------------------------
# Board tests
# --------------------------------------------------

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

# --------------------------------------------------
# Solver tests
# --------------------------------------------------

add_executable(solver-tests
    tests/test_solver.cpp
    src/core/board.cpp
    src/core/solver.cpp
)

target_include_directories(solver-tests PRIVATE
    src/core
)

add_test(
    NAME SolverTests
    COMMAND solver-tests
)

# --------------------------------------------------
# Game tests
# --------------------------------------------------

add_executable(game-tests
    tests/test_game.cpp
    src/core/board.cpp
    src/core/game.cpp
)

target_include_directories(game-tests PRIVATE
    src/core
)

add_test(
    NAME GameTests
    COMMAND game-tests
)

# --------------------------------------------------
# Dataset tests
# --------------------------------------------------

set(SOLVER_DATASET
    "${CMAKE_CURRENT_SOURCE_DIR}/data/processed/solver_test.csv"
)

if(EXISTS "${SOLVER_DATASET}")

    add_test(
        NAME SolverDatasetTests
        COMMAND solver-tests "${SOLVER_DATASET}"
    )

    set_tests_properties(
        SolverDatasetTests
        PROPERTIES TIMEOUT 120
    )

else()

    message(STATUS
        "Solver dataset not found. Dataset tests disabled."
    )

endif()
