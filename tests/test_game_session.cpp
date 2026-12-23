#include "game_session.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

using namespace std::chrono_literals;

using Grid = std::array<std::uint8_t, 81>;

int passed = 0;

void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }

    ++passed;
}

// A fixed instant: tests advance time without waiting.
const SessionTimer::Clock::time_point T0{};

const Grid SOLUTION{
    5, 3, 4, 6, 7, 8, 9, 1, 2,
    6, 7, 2, 1, 9, 5, 3, 4, 8,
    1, 9, 8, 3, 4, 2, 5, 6, 7,

    8, 5, 9, 7, 6, 1, 4, 2, 3,
    4, 2, 6, 8, 5, 3, 7, 9, 1,
    7, 1, 3, 9, 2, 4, 8, 5, 6,

    9, 6, 1, 5, 3, 7, 2, 8, 4,
    2, 8, 7, 4, 1, 9, 6, 3, 5,
    3, 4, 5, 2, 8, 6, 1, 7, 9
};

// Solved grid except for the first two cells (5 and 3).
Puzzle makePuzzle() {
    Puzzle puzzle{
        "09d492265e77",
        Difficulty::Hard,
        SOLUTION
    };

    puzzle.cells[0] = 0;
    puzzle.cells[1] = 0;

    return puzzle;
}

void testTimer() {
    SessionTimer timer;

    check(!timer.isRunning(), "New timer should be stopped");
    check(timer.elapsedSeconds(T0 + 1h) == 0,
          "Stopped timer should not advance");

    timer.start(T0);

    check(timer.isRunning(), "Timer did not start");
    check(timer.elapsedSeconds(T0 + 10s) == 10,
          "Incorrect running time");

    // A repeated start must not restart the interval.
    timer.start(T0 + 5s);

    check(timer.elapsedSeconds(T0 + 10s) == 10,
          "Repeated start lost time");

    timer.stop(T0 + 10s);

    check(!timer.isRunning(), "Timer did not stop");
    check(timer.elapsedSeconds(T0 + 1h) == 10,
          "Paused time was counted");

    // A repeated stop must not add time.
    timer.stop(T0 + 1h);

    check(timer.elapsedSeconds(T0 + 1h) == 10,
          "Repeated stop added time");

    timer.start(T0 + 1h);

    check(timer.elapsedSeconds(T0 + 1h + 5s) == 15,
          "Resumed time is incorrect");
}

void testFractions() {
    SessionTimer timer;

    // Four intervals of 0.5 s must add up to 2 s.
    for (int i = 0; i < 4; ++i) {
        timer.start(T0 + i * 10s);
        timer.stop(T0 + i * 10s + 500ms);
    }

    check(timer.elapsedSeconds(T0) == 2,
          "Pausing lost fractions of a second");
}

void testInitialTime() {
    SessionTimer timer(342);

    check(!timer.isRunning(), "Restored timer should be stopped");

    timer.start(T0);

    check(timer.elapsedSeconds(T0 + 8s) == 350,
          "Initial time was not preserved");

    bool rejected = false;

    try {
        SessionTimer invalid(UINT64_MAX);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }

    check(rejected, "Absurd time was accepted");
}

void testStates() {
    GameSession session = GameSession::fromPuzzle(makePuzzle());

    check(session.puzzleId == "09d492265e77",
          "Incorrect puzzle ID");
    check(session.difficulty == Difficulty::Hard,
          "Incorrect difficulty");
    check(session.state() == SessionState::Paused,
          "New session should be paused");

    session.timer.start(T0);

    check(session.state() == SessionState::Playing,
          "Session should be playing");

    session.timer.stop(T0 + 10s);

    check(session.state() == SessionState::Paused,
          "Session should be paused");

    session.timer.start(T0 + 20s);
    session.game.setValue(0, 5);

    check(session.state() == SessionState::Playing,
          "Incomplete game should be playing");

    session.game.setValue(1, 3);

    // Finished has priority even if the timer is running.
    check(session.state() == SessionState::Finished,
          "Solved game should be finished");

    session.timer.stop(T0 + 30s);

    check(session.state() == SessionState::Finished,
          "Stopping the timer changed the finished state");
}

void testSaveAndRestore(const fs::path& directory) {
    Persistence persistence(directory);

    GameSession session = GameSession::fromPuzzle(makePuzzle());

    session.timer.start(T0);
    session.game.toggleNote(1, 3);
    session.game.setValue(0, 5);

    // Saving must not pause the session.
    persistence.saveActiveGame(session.toSaved(T0 + 90s));

    check(session.state() == SessionState::Playing,
          "Saving changed the session state");
    check(session.game.canUndo(),
          "Saving removed the undo history");

    auto saved = persistence.loadActiveGame();

    check(saved.has_value(), "Session was not saved");

    GameSession restored = GameSession::fromSaved(*saved);

    check(restored.puzzleId == session.puzzleId,
          "Puzzle ID was not restored");
    check(restored.difficulty == session.difficulty,
          "Difficulty was not restored");
    check(restored.timer.elapsedSeconds(T0) == 90,
          "Elapsed time was not restored");
    check(restored.game.getBoard().get(0) == 5,
          "Board was not restored");
    check(restored.game.getNotes(1) == session.game.getNotes(1),
          "Notes were not restored");
    check(restored.state() == SessionState::Paused,
          "Restored session should be paused");
    check(!restored.game.canUndo(),
          "Undo history should be empty");

    // A solved game is recognized when restored.
    session.game.setValue(1, 3);
    persistence.saveActiveGame(session.toSaved(T0 + 95s));
    saved = persistence.loadActiveGame();

    check(saved.has_value() &&
          GameSession::fromSaved(*saved).state() ==
              SessionState::Finished,
          "Restored solved game should be finished");
}

int main() {
    const auto stamp =
        std::chrono::steady_clock::now()
            .time_since_epoch().count();

    const auto directory = fs::temp_directory_path() /
        ("sudoku-session-" + std::to_string(stamp));

    int result = 0;

    try {
        testTimer();
        testFractions();
        testInitialTime();
        std::cout << "Timer: PASS\n";

        testStates();
        std::cout << "States: PASS\n";

        testSaveAndRestore(directory);
        std::cout << "Save and restore: PASS\n";

        std::cout << "Passed checks: " << passed << '\n';
        std::cout << "SUCCESS\n";
    } catch (const std::exception& error) {
        std::cerr << "FAILURE: " << error.what() << '\n';
        result = 1;
    }

    fs::remove_all(directory);

    return result;
}