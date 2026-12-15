#include "persistence.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;

using Ids = std::unordered_set<std::string>;

int passed = 0;

void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }

    ++passed;
}

template <typename Function>
void checkThrows(Function function, const std::string& message) {
    try {
        function();
    } catch (const std::runtime_error&) {
        ++passed;
        return;
    }

    throw std::runtime_error(message);
}

void testCompleted(const fs::path& directory) {
    Persistence persistence(directory);

    const Ids completed{
        "09d492265e77",
        "fde63837f0d8",
        "ceb73e89220f"
    };

    const auto path = directory / "completed.txt";

    // Missing file.
    check(persistence.loadCompleted().empty(),
          "Missing file should return empty set");

    // Save and load.
    persistence.saveCompleted(completed);

    check(fs::exists(path), "Completed file was not created");

    check(persistence.loadCompleted() == completed,
          "Completed IDs were not restored");

    check(!fs::exists(directory / "completed.txt.tmp"),
          "Temporary file was not removed");

    // Replace previous progress.
    const Ids updated{"09d492265e77"};

    persistence.saveCompleted(updated);

    check(persistence.loadCompleted() == updated,
          "Previous progress was not replaced");

    // Invalid ID must preserve previous progress.
    checkThrows([&] {
        persistence.saveCompleted({"invalid"});
    }, "Invalid ID was accepted");

    check(persistence.loadCompleted() == updated,
          "Invalid save modified previous progress");

    // Force a temporary file writing failure.
    const auto temporary = directory / "completed.txt.tmp";

    fs::create_directory(temporary);
    std::ofstream(temporary / "blocker.txt") << "test";

    checkThrows([&] {
        persistence.saveCompleted(completed);
    }, "Expected writing failure");

    check(persistence.loadCompleted() == updated,
          "Failed write damaged previous progress");

    fs::remove_all(temporary);

    // Reset completed puzzles.
    persistence.saveCompleted({});

    check(persistence.loadCompleted().empty(),
          "Completed IDs were not cleared");

    // Corrupted files.
    for (const auto* content : {
        "INVALID_VERSION\n",
        "SUDOKU_COMPLETED_V1\ninvalid\n",
        "SUDOKU_COMPLETED_V1\n09d492265e77\n09d492265e77\n"
    }) {
        std::ofstream(path) << content;

        checkThrows([&] {
            persistence.loadCompleted();
        }, "Corrupted file was accepted");
    }
}

void testActiveGame(const fs::path& directory) {
    Persistence persistence(directory);
    const auto path = directory / "active_game.txt";

    check(!persistence.loadActiveGame().has_value(),
          "Unexpected active game");

    // Create a game with a fixed clue, conflict and notes.
    std::array<std::uint8_t, 81> puzzle{};
    puzzle[0] = 5;

    Game game(puzzle);

    game.setValue(1, 5);
    game.toggleNote(2, 5);
    game.toggleNote(2, 9);

    SavedGame saved{
        "09d492265e77",
        Difficulty::Expert,
        342,
        game.exportState()
    };

    check(game.canUndo(), "Original history is empty");

    persistence.saveActiveGame(saved);

    check(fs::exists(path), "Active file was not created");

    auto loaded = persistence.loadActiveGame();

    check(loaded.has_value(), "Active game was not loaded");

    // Compare metadata.
    check(loaded->puzzleId == saved.puzzleId,
          "Incorrect puzzle ID");

    check(loaded->difficulty == saved.difficulty,
          "Incorrect difficulty");

    check(loaded->elapsedSeconds == saved.elapsedSeconds,
          "Incorrect elapsed time");

    // Compare game state.
    const auto& state = loaded->gameState;

    check(state.original == saved.gameState.original,
          "Original puzzle changed");

    check(state.current.cells == saved.gameState.current.cells,
          "Current board changed");

    check(state.current.notes == saved.gameState.current.notes,
          "Notes changed");

    check(state.historySize == 0,
          "History should not be persisted");

    check(game.canUndo(),
          "Saving modified original history");

    // Restore and continue playing.
    Game restored = Game::fromState(state);

    check(!restored.canUndo(),
          "Restored history must be empty");

    check(restored.isFixed(0),
          "Fixed clue was not preserved");

    check(restored.getBoard().getConflicts() ==
          game.getBoard().getConflicts(),
          "Conflicts were not preserved");

    check(restored.setValue(1, 3),
          "Restored game rejected new move");

    check(restored.getBoard().getConflicts().none(),
          "Restored counters are incorrect");

    check(restored.undo(),
          "Cannot undo new move");

    check(restored.getBoard().get(1) == 5,
          "Undo restored incorrect value");

    check(!restored.canUndo(),
          "Old history was unexpectedly restored");

    // Replace saved progress.
    saved.elapsedSeconds = 500;

    persistence.saveActiveGame(saved);

    loaded = persistence.loadActiveGame();

    check(loaded.has_value() &&
          loaded->elapsedSeconds == 500,
          "Active game was not replaced");

    check(!fs::exists(directory / "active_game.txt.tmp"),
          "Temporary file remains");

    // Reject corrupted files.
    for (const auto* content : {
        "INVALID_VERSION\n",
        "SUDOKU_ACTIVE_V1\n",
        "SUDOKU_ACTIVE_V2\n09d492265e77\n"
    }) {
        std::ofstream(path) << content;

        checkThrows([&] {
            persistence.loadActiveGame();
        }, "Corrupted active game was accepted");
    }

    // Delete active game.
    persistence.clearActiveGame();

    check(!persistence.loadActiveGame().has_value(),
          "Active game was not cleared");

    // Clearing a missing file must be safe.
    persistence.clearActiveGame();
}

int main() {
    const auto stamp =
        std::chrono::steady_clock::now()
            .time_since_epoch().count();

    const auto directory = fs::temp_directory_path() /
        ("sudoku-persistence-" + std::to_string(stamp));

    if (!fs::create_directory(directory)) {
        std::cerr << "Cannot create test directory\n";
        return 1;
    }

    int result = 0;

    try {
        testCompleted(directory);

        std::cout << "Completed puzzles: PASS\n";

        testActiveGame(directory);

        std::cout << "Active game: PASS\n";
        
        std::cout << "Passed checks: " << passed << '\n';
        std::cout << "SUCCESS\n";
    } catch (const std::exception& error) {
        std::cerr << "FAILURE: " << error.what() << '\n';
        result = 1;
    }

    fs::remove_all(directory);

    return result;
}
