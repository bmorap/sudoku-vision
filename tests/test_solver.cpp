#include "board.hpp"
#include "solver.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using Grid = std::array<std::uint8_t, 81>;
using Clock = std::chrono::steady_clock;

int passed = 0;
int failed = 0;

// --------------------------------------------------
// Test utilities
// --------------------------------------------------

void check(bool condition, const std::string& message) {
    if (condition) {
        ++passed;
    } else {
        ++failed;
        std::cerr << "[FAIL] " << message << '\n';
    }
}

Grid parseBoard(const std::string& text) {
    if (text.size() != 81) {
        throw std::invalid_argument(
            "Board must contain exactly 81 characters"
        );
    }

    Grid cells{};

    for (int i = 0; i < 81; ++i) {
        char character = text[i];

        if (character < '0' || character > '9') {
            throw std::invalid_argument(
                "Board contains an invalid character"
            );
        }

        cells[i] = static_cast<std::uint8_t>(
            character - '0'
        );
    }

    return cells;
}

Board createBoard(const Grid& cells) {
    Board board;

    for (int i = 0; i < 81; ++i) {
        board.set(i, cells[i]);
    }

    return board;
}

bool isZeroGrid(const Grid& cells) {
    return std::all_of(
        cells.begin(),
        cells.end(),
        [](std::uint8_t value) {
            return value == 0;
        }
    );
}

bool isBoardPreserved(
    const Board& board,
    const Grid& original
) {
    for (int i = 0; i < 81; ++i) {
        if (board.get(i) != original[i]) {
            return false;
        }
    }

    return true;
}

// --------------------------------------------------
// Independent solution validation
// --------------------------------------------------

bool isValidSolution(
    const Grid& puzzle,
    const Grid& solution
) {
    // All cells must contain digits from 1 to 9.
    // Original clues must remain unchanged.

    for (int i = 0; i < 81; ++i) {
        if (solution[i] < 1 || solution[i] > 9) {
            return false;
        }

        if (puzzle[i] != 0 &&
            puzzle[i] != solution[i]) {
            return false;
        }
    }

    // Compare every pair of cells independently
    // of Board's persistent counters.

    for (int i = 0; i < 81; ++i) {
        int row = i / 9;
        int col = i % 9;

        for (int j = i + 1; j < 81; ++j) {
            if (solution[i] != solution[j]) {
                continue;
            }

            int otherRow = j / 9;
            int otherCol = j % 9;

            bool sameRow = (row == otherRow);

            bool sameColumn = (col == otherCol);

            bool sameBox =
                (row / 3 == otherRow / 3) &&
                (col / 3 == otherCol / 3);

            if (sameRow || sameColumn || sameBox) {
                return false;
            }
        }
    }

    return true;
}

// --------------------------------------------------
// Controlled test cases
// --------------------------------------------------

void testBasicCases() {
    std::cout << "\n=== BASIC SOLVER TESTS ===\n\n";

    const Grid puzzle = parseBoard(
        "530070000"
        "600195000"
        "098000060"
        "800060003"
        "400803001"
        "700020006"
        "060000280"
        "000419005"
        "000080079"
    );

    const Grid expected = parseBoard(
        "534678912"
        "672195348"
        "198342567"
        "859761423"
        "426853791"
        "713924856"
        "961537284"
        "287419635"
        "345286179"
    );

    // Known puzzle

    {
        Board board = createBoard(puzzle);

        Grid solution = Solver::solve(board);

        check(
            solution == expected,
            "Known puzzle matches expected solution"
        );

        check(
            isValidSolution(puzzle, solution),
            "Known puzzle produces a valid solution"
        );

        check(
            isBoardPreserved(board, puzzle),
            "Known puzzle remains unchanged"
        );
    }

    // Already solved puzzle

    {
        Board board = createBoard(expected);

        Grid solution = Solver::solve(board);

        check(
            solution == expected,
            "Already solved board remains solved"
        );

        check(
            isBoardPreserved(board, expected),
            "Already solved input remains unchanged"
        );
    }

    // Single empty cell

    {
        Grid incomplete = expected;
        incomplete[80] = 0;

        Board board = createBoard(incomplete);

        Grid solution = Solver::solve(board);

        check(
            solution == expected,
            "Solve board with one empty cell"
        );

        check(
            isBoardPreserved(board, incomplete),
            "Single-empty-cell input remains unchanged"
        );
    }

    // Initial row conflict

    {
        Grid invalid{};
        invalid[0] = 5;
        invalid[8] = 5;

        Board board = createBoard(invalid);

        Grid solution = Solver::solve(board);

        check(
            isZeroGrid(solution),
            "Reject board with initial row conflict"
        );

        check(
            isBoardPreserved(board, invalid),
            "Conflicting input remains unchanged"
        );
    }

    // Initial column conflict

    {
        Grid invalid{};
        invalid[0] = 5;
        invalid[72] = 5;

        Board board = createBoard(invalid);

        check(
            isZeroGrid(Solver::solve(board)),
            "Reject board with initial column conflict"
        );
    }

    // Initial box conflict

    {
        Grid invalid{};
        invalid[0] = 5;
        invalid[10] = 5;

        Board board = createBoard(invalid);

        check(
            isZeroGrid(Solver::solve(board)),
            "Reject board with initial box conflict"
        );
    }

    // No initial conflicts, but no possible solution.
    //
    // Cell 8 requires digit 9 because of its row,
    // but digit 9 already exists in its column.

    {
        Grid impossible = parseBoard(
            "123456780"
            "000000009"
            "000000000"
            "000000000"
            "000000000"
            "000000000"
            "000000000"
            "000000000"
            "000000000"
        );

        Board board = createBoard(impossible);

        check(
            board.getConflicts().none(),
            "Impossible board has no initial conflicts"
        );

        check(
            isZeroGrid(Solver::solve(board)),
            "Reject impossible board without conflicts"
        );

        check(
            isBoardPreserved(board, impossible),
            "Impossible input remains unchanged"
        );
    }

    // Completely empty board.
    // Multiple solutions exist; any valid one is accepted.

    {
        Grid empty{};

        Board board = createBoard(empty);

        Grid solution = Solver::solve(board);

        check(
            isValidSolution(empty, solution),
            "Solve empty board"
        );

        check(
            isBoardPreserved(board, empty),
            "Empty input remains unchanged"
        );
    }

    std::cout << "Basic checks passed: "
              << passed << '\n';

    std::cout << "Basic checks failed: "
              << failed << '\n';
}

// --------------------------------------------------
// Performance statistics
// --------------------------------------------------

struct TimingStats {
    std::vector<double> times;
};

double percentile(
    const std::vector<double>& sorted,
    double p
) {
    if (sorted.empty()) {
        return 0.0;
    }

    double position =
        p * static_cast<double>(sorted.size() - 1);

    std::size_t lower =
        static_cast<std::size_t>(std::floor(position));

    std::size_t upper =
        static_cast<std::size_t>(std::ceil(position));

    double fraction =
        position - static_cast<double>(lower);

    return sorted[lower] +
           fraction * (sorted[upper] - sorted[lower]);
}

void printStatistics(
    const std::string& title,
    const TimingStats& statistics
) {
    if (statistics.times.empty()) {
        return;
    }

    std::vector<double> sorted = statistics.times;

    std::sort(sorted.begin(), sorted.end());

    double total = std::accumulate(
        sorted.begin(),
        sorted.end(),
        0.0
    );

    double average =
        total / static_cast<double>(sorted.size());

    std::cout << "\n=== " << title << " ===\n\n";

    std::cout << std::fixed << std::setprecision(6);

    std::cout << "Samples:      "
              << sorted.size() << '\n';

    std::cout << "Total:        "
              << total << " ms\n";

    std::cout << "Average:      "
              << average << " ms\n";

    std::cout << "Minimum:      "
              << sorted.front() << " ms\n";

    std::cout << "Median:       "
              << percentile(sorted, 0.50) << " ms\n";

    std::cout << "95th pct:     "
              << percentile(sorted, 0.95) << " ms\n";

    std::cout << "99th pct:     "
              << percentile(sorted, 0.99) << " ms\n";

    std::cout << "Maximum:      "
              << sorted.back() << " ms\n";
}

// --------------------------------------------------
// Empty-cell groups
// --------------------------------------------------

int getMissingGroup(int missing) {
    if (missing <= 20) {
        return 0;
    }

    if (missing <= 30) {
        return 1;
    }

    if (missing <= 40) {
        return 2;
    }

    if (missing <= 50) {
        return 3;
    }

    if (missing <= 60) {
        return 4;
    }

    return 5;
}

// --------------------------------------------------
// Dataset test
// --------------------------------------------------

void testDataset(const std::string& path) {
    std::ifstream file(path);

    if (!file.is_open()) {
        throw std::runtime_error(
            "Could not open dataset: " + path
        );
    }

    std::string line;

    // Read and validate the CSV header.

    if (!std::getline(file, line)) {
        throw std::runtime_error(
            "Dataset is empty"
        );
    }

    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    if (line != "puzzle,solution,missing") {
        throw std::runtime_error(
            "Unexpected CSV header: " + line
        );
    }

    int loaded = 0;
    int solved = 0;
    int valid = 0;
    int matching = 0;
    int alternative = 0;
    int preserved = 0;
    int datasetFailures = 0;

    TimingStats allTimes;

    std::array<TimingStats, 6> groupTimes{};

    const std::array<std::string, 6> groupNames{
        "0-20",
        "21-30",
        "31-40",
        "41-50",
        "51-60",
        "61-81"
    };

    double slowestTime = -1.0;
    std::string slowestPuzzle;

    std::cout << "\n=== DATASET SOLVER TEST ===\n\n";

    std::cout << "Dataset: " << path << '\n';

    while (std::getline(file, line)) {
        if (line.empty() || line == "\r") {
            continue;
        }

        ++loaded;

        std::istringstream stream(line);

        std::string puzzleText;
        std::string solutionText;
        std::string missingText;

        try {
            if (!std::getline(stream, puzzleText, ',') ||
                !std::getline(stream, solutionText, ',') ||
                !std::getline(stream, missingText)) {
                throw std::runtime_error(
                    "Invalid CSV row"
                );
            }

            if (!missingText.empty() &&
                missingText.back() == '\r') {
                missingText.pop_back();
            }

            Grid puzzle = parseBoard(puzzleText);

            Grid expected = parseBoard(solutionText);

            if (!isValidSolution(puzzle, expected)) {
                throw std::runtime_error(
                    "Invalid reference solution"
                );
            }

            int missing = static_cast<int>(
                std::count(
                    puzzle.begin(),
                    puzzle.end(),
                    0
                )
            );

            if (missingText != std::to_string(missing)) {
                throw std::runtime_error(
                    "Incorrect missing-cell count"
                );
            }

            Board board = createBoard(puzzle);

            // Measure only the Solver call.

            const auto start = Clock::now();

            Grid solution = Solver::solve(board);

            const auto end = Clock::now();

            double elapsed =
                std::chrono::duration<double, std::milli>(
                    end - start
                ).count();

            allTimes.times.push_back(elapsed);

            int group = getMissingGroup(missing);

            groupTimes[group].times.push_back(elapsed);

            if (elapsed > slowestTime) {
                slowestTime = elapsed;
                slowestPuzzle = puzzleText;
            }

            bool hasSolution = !isZeroGrid(solution);

            bool validSolution =
                isValidSolution(puzzle, solution);

            bool originalPreserved =
                isBoardPreserved(board, puzzle);

            if (hasSolution) {
                ++solved;
            }

            if (validSolution) {
                ++valid;

                if (solution == expected) {
                    ++matching;
                } else {
                    ++alternative;
                }
            }

            if (originalPreserved) {
                ++preserved;
            }

            bool success =
                hasSolution &&
                validSolution &&
                originalPreserved;

            if (!success) {
                ++datasetFailures;

                std::cerr
                    << "\nPuzzle: " << puzzleText
                    << "\nHas solution: "
                    << hasSolution
                    << "\nValid solution: "
                    << validSolution
                    << "\nOriginal preserved: "
                    << originalPreserved
                    << '\n';
            }

            check(
                success,
                "Dataset puzzle " +
                    std::to_string(loaded)
            );

        } catch (const std::exception& error) {
            ++datasetFailures;

            check(
                false,
                "Dataset puzzle " +
                    std::to_string(loaded) +
                    ": " + error.what()
            );
        }

        if (loaded % 10 == 0) {
            std::cout << "Processed "
                      << loaded
                      << " puzzles\n";
        }
    }

    if (file.bad()) {
        throw std::runtime_error(
            "Error while reading dataset"
        );
    }

    if (loaded == 0) {
        throw std::runtime_error(
            "Dataset contains no puzzles"
        );
    }

    std::cout << "\n=== DATASET RESULTS ===\n\n";

    std::cout << "Puzzles loaded:              "
              << loaded << '\n';

    std::cout << "Nonzero results:             "
              << solved << '\n';

    std::cout << "Valid solutions:             "
              << valid << '\n';

    std::cout << "Matching dataset solutions:  "
              << matching << '\n';

    std::cout << "Alternative valid solutions: "
              << alternative << '\n';

    std::cout << "Original boards preserved:   "
              << preserved << '\n';

    std::cout << "Failed puzzles:              "
              << datasetFailures << '\n';

    printStatistics(
        "OVERALL PERFORMANCE",
        allTimes
    );

    std::cout << "\n=== PERFORMANCE BY EMPTY CELLS ===\n\n";

    std::cout << std::left
              << std::setw(12) << "Empty cells"
              << std::setw(10) << "Samples"
              << std::setw(16) << "Average (ms)"
              << std::setw(16) << "Median (ms)"
              << std::setw(16) << "Max (ms)"
              << '\n';

    for (std::size_t i = 0; i < groupTimes.size(); ++i) {
        auto times = groupTimes[i].times;

        if (times.empty()) {
            continue;
        }

        std::sort(times.begin(), times.end());

        double total = std::accumulate(
            times.begin(),
            times.end(),
            0.0
        );

        double average =
            total / static_cast<double>(times.size());

        std::cout
            << std::left
            << std::setw(12) << groupNames[i]
            << std::setw(10) << times.size()
            << std::setw(16) << average
            << std::setw(16) << percentile(times, 0.50)
            << std::setw(16) << times.back()
            << '\n';
    }

    if (!slowestPuzzle.empty()) {
        std::cout << "\n=== SLOWEST PUZZLE ===\n\n";

        std::cout << slowestPuzzle << '\n';

        std::cout << "Solving time: "
                  << slowestTime
                  << " ms\n";
    }
}

// --------------------------------------------------
// Main
// --------------------------------------------------

int main(int argc, char* argv[]) {
    std::cout << "\n=== SUDOKU SOLVER TESTS ===\n";

    try {
        testBasicCases();
    } catch (const std::exception& error) {
        check(
            false,
            std::string("Basic tests: ") +
                error.what()
        );
    }

    if (argc > 1) {
        try {
            testDataset(argv[1]);
        } catch (const std::exception& error) {
            check(
                false,
                std::string("Dataset tests: ") +
                    error.what()
            );
        }
    } else {
        std::cout
            << "\nDataset not provided. "
            << "Running basic tests only.\n";
    }

    std::cout << "\n=== TEST SUMMARY ===\n\n";

    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';
    std::cout << "Total:  " << passed + failed << '\n';

    return failed == 0 ? 0 : 1;
}
