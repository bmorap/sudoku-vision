#include "persistence.hpp"
#include "crc32.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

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

    // Delete active game.
    persistence.clearActiveGame();

    check(!persistence.loadActiveGame().has_value(),
          "Active game was not cleared");

    // Clearing a missing file must be safe.
    persistence.clearActiveGame();
}

// --------------------------------------------------
// Damaged files
// --------------------------------------------------

std::string readText(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);

    return std::string(
        (std::istreambuf_iterator<char>(input)),
        std::istreambuf_iterator<char>()
    );
}

void writeText(const fs::path& path, const std::string& text) {
    std::ofstream(path, std::ios::binary) << text;
}

SavedGame makeSaved(std::uint64_t seconds) {
    std::array<std::uint8_t, 81> puzzle{};
    puzzle[0] = 5;

    return SavedGame{
        "09d492265e77",
        Difficulty::Easy,
        seconds,
        Game(puzzle).exportState()
    };
}

void testChecksum() {
    // Published reference value for CRC-32.
    static_assert(crc32("123456789") == 0xCBF43926);

    check(crc32("") == 0, "Incorrect empty checksum");
    check(crc32("sudoku") != crc32("sudokv"),
          "Different texts have the same checksum");
}

// Damages every byte, one at a time.
void testEveryByte(const fs::path& directory) {
    Persistence persistence(directory);
    const auto path = directory / "active_game.txt";

    persistence.saveActiveGame(makeSaved(100));
    persistence.saveActiveGame(makeSaved(200));

    const std::string healthy = readText(path);
    bool allRecovered = true;

    for (std::size_t i = 0; i < healthy.size(); ++i) {
        std::string damaged = healthy;
        damaged[i] = static_cast<char>(damaged[i] ^ 1);
        writeText(path, damaged);

        LoadStatus status{};
        const auto loaded = persistence.loadActiveGame(&status);

        allRecovered = allRecovered &&
            status == LoadStatus::Recovered &&
            loaded.has_value() &&
            loaded->elapsedSeconds == 100;
    }

    check(allRecovered, "A damaged byte was not detected");

    // Truncated and empty files.
    for (const auto& text : {
        healthy.substr(0, healthy.size() / 2),
        std::string{}
    }) {
        writeText(path, text);

        LoadStatus status{};
        const auto loaded = persistence.loadActiveGame(&status);

        check(status == LoadStatus::Recovered && loaded.has_value(),
              "Incomplete file was not recovered");
    }

    // Saving must not replace the good backup with damaged data.
    persistence.saveActiveGame(makeSaved(300));
    writeText(path, "damaged again");

    auto loaded = persistence.loadActiveGame();

    check(loaded.has_value() && loaded->elapsedSeconds == 100,
          "Damaged data replaced the backup");

    // A missing main file also uses the backup.
    fs::remove(path);
    loaded = persistence.loadActiveGame();

    check(loaded.has_value() && loaded->elapsedSeconds == 100,
          "Missing file was not recovered");

    // After clearing, the backup must not come back.
    persistence.saveActiveGame(makeSaved(400));
    persistence.clearActiveGame();

    LoadStatus status{};

    check(!persistence.loadActiveGame(&status).has_value() &&
          status == LoadStatus::Ok,
          "Cleared game came back");
}

void testLostFiles(const fs::path& directory) {
    Persistence persistence(directory);
    const auto path = directory / "completed.txt";
    const Ids ids{"09d492265e77"};

    persistence.saveCompleted({});
    persistence.saveCompleted(ids);

    // Old formats have no checksum.
    writeText(path, "SUDOKU_COMPLETED_V1\n09d492265e77\n");
    writeText(directory / "completed.txt.bak", "damaged");

    LoadStatus status{};

    check(persistence.loadCompleted(&status).empty() &&
          status == LoadStatus::Lost,
          "Lost file was not reported");

    check(readText(directory / "completed.txt.corrupt") ==
              "SUDOKU_COMPLETED_V1\n09d492265e77\n",
          "Damaged file was not preserved");

    // The next load is clean, and saving works again.
    persistence.loadCompleted(&status);

    check(status == LoadStatus::Ok, "Lost file was reported twice");

    persistence.saveCompleted(ids);

    check(persistence.loadCompleted(&status) == ids &&
          status == LoadStatus::Ok,
          "Cannot save after losing a file");

    // If it cannot be set aside, do not continue.
    fs::remove(directory / "completed.txt.corrupt");
    fs::create_directory(directory / "completed.txt.corrupt");
    writeText(path, "damaged");
    fs::remove(directory / "completed.txt.bak");

    checkThrows([&] {
        persistence.loadCompleted();
    }, "Continued without preserving the file");

    check(readText(path) == "damaged", "Damaged file was modified");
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

        testChecksum();
        testEveryByte(directory / "damaged");
        testLostFiles(directory / "lost");

        std::cout << "Damaged files: PASS\n";

        std::cout << "Passed checks: " << passed << '\n';
        std::cout << "SUCCESS\n";
    } catch (const std::exception& error) {
        std::cerr << "FAILURE: " << error.what() << '\n';
        result = 1;
    }

    fs::remove_all(directory);

    return result;
}