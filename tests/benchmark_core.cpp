#include "board.hpp"
#include "solver.hpp"
#include "game.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <stdexcept>

// Linux resource usage
#include <sys/resource.h>

using Grid = std::array<std::uint8_t, 81>;
using Clock = std::chrono::steady_clock;

// --------------------------------------------------
// Timing utilities
// --------------------------------------------------

double elapsedUs(
    Clock::time_point start,
    Clock::time_point end
) {
    return std::chrono::duration<double, std::micro>(
        end - start
    ).count();
}

void printTime(const char* name, double microseconds) {
    std::cout
        << name << ": "
        << microseconds << " us ("
        << microseconds / 1000.0 << " ms)\n";
}

// --------------------------------------------------
// Resource usage utilities
// --------------------------------------------------

rusage getUsage() {
    rusage usage{};

    if (getrusage(RUSAGE_SELF, &usage) != 0) {
        throw std::runtime_error(
            "Could not obtain resource usage"
        );
    }

    return usage;
}

double cpuTimeMs(const timeval& time) {
    return time.tv_sec * 1000.0 +
           time.tv_usec / 1000.0;
}

// --------------------------------------------------
// Benchmark puzzle
// --------------------------------------------------

Grid createPuzzle() {
    constexpr char text[] =
        "530070000"
        "600195000"
        "098000060"
        "800060003"
        "400803001"
        "700020006"
        "060000280"
        "000419005"
        "000080079";

    static_assert(sizeof(text) == 82);

    Grid puzzle{};

    for (int i = 0; i < 81; ++i) {
        puzzle[i] = static_cast<std::uint8_t>(
            text[i] - '0'
        );
    }

    return puzzle;
}

// --------------------------------------------------
// Benchmark
// --------------------------------------------------

int main() {
    try {
        const Grid puzzle = createPuzzle();

        int clues = 0;
        int actions = 0;

        for (const auto value : puzzle) {
            if (value != 0) {
                ++clues;
            }
        }

        const rusage usageBefore = getUsage();

        const auto totalStart = Clock::now();

        // ------------------------------------------
        // Game initialization
        // ------------------------------------------

        const auto initStart = Clock::now();

        Game game(puzzle);

        const auto initEnd = Clock::now();

        // ------------------------------------------
        // Solve puzzle once
        // ------------------------------------------

        const auto solverStart = Clock::now();

        const Grid solution = Solver::solve(
            game.getBoard()
        );

        const auto solverEnd = Clock::now();

        // Validate solver output before gameplay.

        for (int i = 0; i < 81; ++i) {
            if (solution[i] < 1 || solution[i] > 9) {
                throw std::runtime_error(
                    "Solver returned an invalid solution"
                );
            }

            if (puzzle[i] != 0 &&
                puzzle[i] != solution[i]) {
                throw std::runtime_error(
                    "Solver modified an original clue"
                );
            }
        }

        // ------------------------------------------
        // Gameplay simulation
        // ------------------------------------------

        auto apply = [&](bool success) {
            if (!success) {
                throw std::runtime_error(
                    "Unexpected rejected game action"
                );
            }

            ++actions;
        };

        const auto gameplayStart = Clock::now();

        // Add two notes to every editable cell.

        for (int i = 0; i < 81; ++i) {
            if (game.isFixed(i)) {
                continue;
            }

            const int correct = solution[i];
            const int alternative = correct % 9 + 1;

            apply(game.toggleNote(i, correct));
            apply(game.toggleNote(i, alternative));
        }

        // Complete the game.

        bool simulatedMistake = false;

        for (int i = 0; i < 81; ++i) {
            if (game.isFixed(i)) {
                continue;
            }

            const int correct = solution[i];

            if (!simulatedMistake) {

                // Insert an incorrect value.

                const int wrong = correct % 9 + 1;

                apply(game.setValue(i, wrong));

                // Replace the incorrect value.

                apply(game.setValue(i, correct));

                // Erase the correct value.

                apply(game.erase(i));

                // Undo the erasure.

                apply(game.undo());

                simulatedMistake = true;

            } else {

                apply(game.setValue(i, correct));
            }
        }

        const auto gameplayEnd = Clock::now();

        // ------------------------------------------
        // Victory verification
        // ------------------------------------------

        const auto victoryStart = Clock::now();

        const bool solved = game.isSolved();

        const auto victoryEnd = Clock::now();

        const auto totalEnd = Clock::now();

        const rusage usageAfter = getUsage();

        // ------------------------------------------
        // Calculate measurements
        // ------------------------------------------

        const double initUs = elapsedUs(
            initStart, initEnd
        );

        const double solverUs = elapsedUs(
            solverStart, solverEnd
        );

        const double gameplayUs = elapsedUs(
            gameplayStart, gameplayEnd
        );

        const double victoryUs = elapsedUs(
            victoryStart, victoryEnd
        );

        const double totalUs = elapsedUs(
            totalStart, totalEnd
        );

        const double userCpuMs =
            cpuTimeMs(usageAfter.ru_utime) -
            cpuTimeMs(usageBefore.ru_utime);

        const double systemCpuMs =
            cpuTimeMs(usageAfter.ru_stime) -
            cpuTimeMs(usageBefore.ru_stime);

        const long peakRssKiB =
            usageAfter.ru_maxrss;

        // ------------------------------------------
        // Report
        // ------------------------------------------

        std::cout
            << std::fixed
            << std::setprecision(3);

        std::cout
            << "\n=== SUDOKU CORE BENCHMARK ===\n\n";

        std::cout << "--- GAME INFORMATION ---\n";

        std::cout
            << "Original clues: " << clues << '\n'
            << "Empty cells: " << 81 - clues << '\n'
            << "Solver calls: 1\n"
            << "Player actions: " << actions << '\n'
            << "Solved: "
            << (solved ? "YES" : "NO") << '\n';

        std::cout << "\n--- EXECUTION TIMES ---\n";

        printTime("Game initialization", initUs);
        printTime("Solver", solverUs);
        printTime("Gameplay", gameplayUs);
        printTime("Victory verification", victoryUs);
        printTime("Total Core execution", totalUs);

        if (actions > 0) {
            std::cout
                << "Average time per action: "
                << gameplayUs / actions
                << " us\n";
        }

        std::cout << "\n--- CPU USAGE ---\n";

        std::cout
            << "User CPU time: "
            << userCpuMs << " ms\n"
            << "System CPU time: "
            << systemCpuMs << " ms\n"
            << "Total CPU time: "
            << userCpuMs + systemCpuMs << " ms\n";

        std::cout << "\n--- OBJECT MEMORY ---\n";

        std::cout
            << "sizeof(Grid): "
            << sizeof(Grid) << " bytes\n"

            << "sizeof(Board): "
            << sizeof(Board) << " bytes\n"

            << "sizeof(bitset<9>): "
            << sizeof(std::bitset<9>) << " bytes\n"

            << "sizeof(Game): "
            << sizeof(Game) << " bytes\n"

            << "Game size: "
            << sizeof(Game) / 1024.0 << " KiB\n";

        std::cout << "\n--- PROCESS MEMORY ---\n";

        std::cout
            << "Initial peak RSS: "
            << usageBefore.ru_maxrss << " KiB\n"

            << "Final peak RSS: "
            << peakRssKiB << " KiB\n"

            << "Peak resident memory: "
            << peakRssKiB / 1024.0 << " MiB\n";

        std::cout << "\n--- SYSTEM ACTIVITY ---\n";

        std::cout
            << "Minor page faults: "
            << usageAfter.ru_minflt -
               usageBefore.ru_minflt
            << '\n'

            << "Major page faults: "
            << usageAfter.ru_majflt -
               usageBefore.ru_majflt
            << '\n'

            << "Voluntary context switches: "
            << usageAfter.ru_nvcsw -
               usageBefore.ru_nvcsw
            << '\n'

            << "Involuntary context switches: "
            << usageAfter.ru_nivcsw -
               usageBefore.ru_nivcsw
            << '\n';

        std::cout
            << "\nBenchmark completed: "
            << (solved ? "SUCCESS" : "FAILURE")
            << "\n\n";

        return solved ? 0 : 1;

    } catch (const std::exception& error) {
        std::cerr
            << "Benchmark failed: "
            << error.what() << '\n';

        return 1;
    }
}
