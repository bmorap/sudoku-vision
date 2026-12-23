
cmake_minimum_required(VERSION 3.20)

project(SudokuVision LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Quick Test)

# Lets the QML files in src/ui/qml find each other and Theme.
qt_policy(SET QTP0004 NEW)

# --------------------------------------------------
# Main application
# --------------------------------------------------

qt_add_executable(sudoku-vision
    src/main.cpp
    src/ui/game_controller.cpp
    src/ui/board_model.cpp
    src/application/application.cpp
    src/application/game_session.cpp
    src/data/persistence.cpp
    src/data/catalog.cpp
    src/core/board.cpp
    src/core/game.cpp
)

set_target_properties(sudoku-vision PROPERTIES AUTOMOC ON)

# Theme is a single object shared by all the QML files.
set_source_files_properties(src/ui/qml/Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
)

qt_add_qml_module(sudoku-vision
    URI SudokuVision
    RESOURCE_PREFIX /qt/qml
    QML_FILES
        src/ui/qml/Main.qml
        src/ui/qml/MenuScreen.qml
        src/ui/qml/GameScreen.qml
        src/ui/qml/ConfirmDialog.qml
        src/ui/qml/Card.qml
        src/ui/qml/VictoryCard.qml
        src/ui/qml/Trophy.qml
        src/ui/qml/Board.qml
        src/ui/qml/Cell.qml
        src/ui/qml/AppButton.qml
        src/ui/qml/Theme.qml
)

target_include_directories(sudoku-vision PRIVATE
    src/ui
    src/application
    src/data
    src/core
)

# Development path. It will change when the program is installable.
target_compile_definitions(sudoku-vision PRIVATE
    CATALOG_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/data/catalog"
)

target_link_libraries(sudoku-vision PRIVATE
    Qt6::Quick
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

# --------------------------------------------------
# Core benchmark
# --------------------------------------------------

add_executable(core-benchmark
    tests/benchmark_core.cpp
    src/core/board.cpp
    src/core/solver.cpp
    src/core/game.cpp
)

target_include_directories(core-benchmark PRIVATE
    src/core
)

add_executable(catalog-tests
    tests/test_catalog.cpp
    src/data/catalog.cpp
    src/core/board.cpp
    src/core/game.cpp
)

target_include_directories(catalog-tests PRIVATE
    src/data
    src/core
)

add_test(
    NAME CatalogTests
    COMMAND catalog-tests
        "${CMAKE_CURRENT_SOURCE_DIR}/data/catalog"
)

add_executable(persistence-tests
    tests/test_persistence.cpp
    src/data/persistence.cpp
    src/data/catalog.cpp
    src/core/board.cpp
    src/core/game.cpp
)

target_include_directories(persistence-tests PRIVATE
    src/data
    src/core
)

add_test(NAME PersistenceTests COMMAND persistence-tests)

# --------------------------------------------------
# Game session tests
# --------------------------------------------------

add_executable(session-tests
    tests/test_game_session.cpp
    src/application/game_session.cpp
    src/data/persistence.cpp
    src/data/catalog.cpp
    src/core/board.cpp
    src/core/game.cpp
)

target_include_directories(session-tests PRIVATE
    src/application
    src/data
    src/core
)

add_test(NAME GameSessionTests COMMAND session-tests)

# --------------------------------------------------
# Application tests
# --------------------------------------------------

add_executable(application-tests
    tests/test_application.cpp
    src/application/application.cpp
    src/application/game_session.cpp
    src/data/persistence.cpp
    src/data/catalog.cpp
    src/core/board.cpp
    src/core/game.cpp
    src/core/solver.cpp
)

target_include_directories(application-tests PRIVATE
    src/application
    src/data
    src/core
)

add_test(
    NAME ApplicationTests
    COMMAND application-tests
        "${CMAKE_CURRENT_SOURCE_DIR}/data/catalog"
)


# --------------------------------------------------
# Board model tests (Qt)
# --------------------------------------------------

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Test)

add_executable(board-model-tests
    tests/test_board_model.cpp
    src/ui/board_model.cpp
    src/core/board.cpp
    src/core/game.cpp
)

set_target_properties(board-model-tests PROPERTIES AUTOMOC ON)

target_include_directories(board-model-tests PRIVATE
    src/ui
    src/core
)

target_link_libraries(board-model-tests PRIVATE
    Qt6::Core
    Qt6::Test
)

add_test(NAME BoardModelTests COMMAND board-model-tests)

# --------------------------------------------------
# Game controller tests (Qt)
# --------------------------------------------------

add_executable(game-controller-tests
    tests/test_game_controller.cpp
    src/ui/game_controller.cpp
    src/ui/board_model.cpp
    src/application/application.cpp
    src/application/game_session.cpp
    src/data/persistence.cpp
    src/data/catalog.cpp
    src/core/board.cpp
    src/core/game.cpp
)

set_target_properties(game-controller-tests PROPERTIES AUTOMOC ON)

target_include_directories(game-controller-tests PRIVATE
    src/ui
    src/application
    src/data
    src/core
)

target_link_libraries(game-controller-tests PRIVATE
    Qt6::Core
    Qt6::Test
)

add_test(NAME GameControllerTests COMMAND game-controller-tests)