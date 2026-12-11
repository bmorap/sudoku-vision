#include "board.hpp"

#include <iostream>
#include <string>
#include <stdexcept>
#include <random>

int passed = 0;
int failed = 0;

void check(bool condition, const std::string& message) {
    if (condition) {
        ++passed;
        std::cout << "[PASS] " << message << '\n';
    } else {
        ++failed;
        std::cout << "[FAIL] " << message << '\n';
    }
}

// --------------------------------------------------
// Initialization
// --------------------------------------------------

void testInitialization() {
    Board board;

    bool allEmpty = true;
    bool allValid = true;

    for (int i = 0; i < 81; ++i) {
        if (board.get(i) != 0) {
            allEmpty = false;
        }

        if (!board.isCellValid(i)) {
            allValid = false;
        }
    }

    check(allEmpty, "All cells start empty");
    check(allValid, "All empty cells are valid");
}

// --------------------------------------------------
// Get and set
// --------------------------------------------------

void testGetSet() {
    Board board;

    board.set(0, 1);
    check(board.get(0) == 1, "Write first cell");

    board.set(80, 9);
    check(board.get(80) == 9, "Write last cell");

    board.set(40, 5);
    check(board.get(40) == 5, "Write middle cell");

    board.set(40, 7);
    check(board.get(40) == 7, "Replace value");

    board.set(40, 0);
    check(board.get(40) == 0, "Clear cell");

    check(board.get(0) == 1, "Other cells remain unchanged");
}

// --------------------------------------------------
// Invalid arguments
// --------------------------------------------------

template <typename Exception, typename Function>
void checkThrows(
    Function function,
    const std::string& message
) {
    try {
        function();
        check(false, message);
    } catch (const Exception&) {
        check(true, message);
    } catch (...) {
        check(false, message + " - wrong exception");
    }
}

void testInvalidArguments() {
    Board board;

    checkThrows<std::out_of_range>(
        [&]() { board.get(-1); },
        "Reject negative get index"
    );

    checkThrows<std::out_of_range>(
        [&]() { board.get(81); },
        "Reject get index 81"
    );

    checkThrows<std::out_of_range>(
        [&]() { board.set(-1, 5); },
        "Reject negative set index"
    );

    checkThrows<std::out_of_range>(
        [&]() { board.set(81, 5); },
        "Reject set index 81"
    );

    checkThrows<std::invalid_argument>(
        [&]() { board.set(0, -1); },
        "Reject negative value"
    );

    checkThrows<std::invalid_argument>(
        [&]() { board.set(0, 10); },
        "Reject value greater than 9"
    );

    checkThrows<std::out_of_range>(
        [&]() { board.isCellValid(-1); },
        "Reject invalid validation index"
    );

    checkThrows<std::out_of_range>(
        [&]() { board.getCellConflicts(81); },
        "Reject invalid conflict index"
    );
}

// --------------------------------------------------
// Individual conflicts
// --------------------------------------------------

void testRowConflict() {
    Board board;

    board.set(0, 5);
    board.set(8, 5);

    check(
        board.getCellConflicts(0) == Board::ROW_CONFLICT,
        "Detect row-only conflict"
    );

    check(
        board.getCellConflicts(8) == Board::ROW_CONFLICT,
        "Both repeated cells report row conflict"
    );
}

void testColumnConflict() {
    Board board;

    board.set(0, 5);
    board.set(72, 5);

    check(
        board.getCellConflicts(0) == Board::COLUMN_CONFLICT,
        "Detect column-only conflict"
    );

    check(
        board.getCellConflicts(72) == Board::COLUMN_CONFLICT,
        "Both repeated cells report column conflict"
    );
}

void testBoxConflict() {
    Board board;

    board.set(0, 5);
    board.set(10, 5);

    check(
        board.getCellConflicts(0) == Board::BOX_CONFLICT,
        "Detect box-only conflict"
    );

    check(
        board.getCellConflicts(10) == Board::BOX_CONFLICT,
        "Both repeated cells report box conflict"
    );
}

// --------------------------------------------------
// All eight conflict masks
// --------------------------------------------------

void testAllConflictMasks() {
    for (int mask = 0; mask < 8; ++mask) {
        Board board;

        board.set(40, 5);

        if (mask & Board::ROW_CONFLICT) {
            board.set(36, 5);
        }

        if (mask & Board::COLUMN_CONFLICT) {
            board.set(4, 5);
        }

        if (mask & Board::BOX_CONFLICT) {
            board.set(30, 5);
        }

        check(
            board.getCellConflicts(40) == mask,
            "Conflict mask " + std::to_string(mask)
        );

        check(
            board.isCellValid(40) == (mask == 0),
            "Cell validity for mask " + std::to_string(mask)
        );
    }
}

// --------------------------------------------------
// Counter updates
// --------------------------------------------------

void testRepeatedWrite() {
    Board board;

    for (int i = 0; i < 100; ++i) {
        board.set(40, 5);
    }

    check(
        board.isCellValid(40),
        "Repeated writes do not increase counters"
    );

    board.set(40, 0);
    board.set(36, 5);

    check(
        board.isCellValid(36),
        "No phantom conflict after clearing repeated write"
    );
}

void testClearCell() {
    Board board;

    board.set(0, 5);
    board.set(8, 5);

    check(!board.isCellValid(0), "Conflict before clearing");

    board.set(8, 0);

    check(board.isCellValid(0), "Clearing resolves conflict");
    check(board.isCellValid(8), "Cleared cell is valid");
}

void testReplaceValue() {
    Board board;

    board.set(0, 5);
    board.set(4, 5);
    board.set(8, 7);

    board.set(4, 7);

    check(
        board.isCellValid(0),
        "Replacing value removes previous conflict"
    );

    check(
        !board.isCellValid(4),
        "Replacing value detects new conflict"
    );

    check(
        !board.isCellValid(8),
        "Existing cell detects new conflict"
    );
}

void testMultipleDuplicates() {
    Board board;

    board.set(0, 5);
    board.set(4, 5);
    board.set(8, 5);

    check(!board.isCellValid(0), "Three repeated values");

    board.set(4, 0);

    check(
        !board.isCellValid(0),
        "Removing one of three duplicates keeps conflict"
    );

    board.set(8, 0);

    check(
        board.isCellValid(0),
        "Removing second duplicate resolves conflict"
    );
}

void testIndependentConflicts() {
    Board board;

    board.set(40, 5);
    board.set(36, 5);
    board.set(4, 5);
    board.set(30, 5);

    board.set(36, 0);

    check(
        board.getCellConflicts(40) ==
            (Board::COLUMN_CONFLICT | Board::BOX_CONFLICT),
        "Removing row conflict preserves other conflicts"
    );

    board.set(4, 0);

    check(
        board.getCellConflicts(40) == Board::BOX_CONFLICT,
        "Removing column conflict preserves box conflict"
    );

    board.set(30, 0);

    check(
        board.getCellConflicts(40) == Board::NO_CONFLICT,
        "All conflicts resolved"
    );
}

// --------------------------------------------------
// Maximum counter value
// --------------------------------------------------

void testMaximumCount() {
    Board board;

    for (int i = 0; i < 9; ++i) {
        board.set(i, 9);
    }

    check(
        !board.isCellValid(0),
        "Detect nine identical digits"
    );

    for (int i = 1; i < 9; ++i) {
        board.set(i, 0);
    }

    check(
        board.isCellValid(0),
        "Counters correctly decrease from nine to one"
    );

    board.set(0, 0);

    check(
        board.get(0) == 0,
        "Last repeated digit is cleared"
    );

    board.set(1, 9);

    check(
        board.getCellConflicts(1) == Board::NO_CONFLICT,
        "No phantom conflict after clearing and reinserting"
    );
}

// --------------------------------------------------
// Unrelated and empty cells
// --------------------------------------------------

void testUnrelatedCells() {
    Board board;

    board.set(0, 5);
    board.set(8, 5);
    board.set(4, 7);
    board.set(40, 5);

    check(
        board.getCellConflicts(0) == Board::ROW_CONFLICT,
        "First repeated digit has row-only conflict"
    );

    check(
        board.getCellConflicts(8) == Board::ROW_CONFLICT,
        "Second repeated digit has row-only conflict"
    );

    check(
        board.getCellConflicts(4) == Board::NO_CONFLICT,
        "Different digit in conflicting row remains valid"
    );

    check(
        board.getCellConflicts(40) == Board::NO_CONFLICT,
        "Same digit in unrelated regions remains valid"
    );

    check(
        board.getCellConflicts(1) == Board::NO_CONFLICT,
        "Empty cell in conflicting row remains valid"
    );
}

// --------------------------------------------------
// Rejected writes preserve state
// --------------------------------------------------

void testRejectedWrite() {
    Board board;

    board.set(0, 5);
    board.set(8, 5);

    auto previousMask = board.getCellConflicts(0);

    checkThrows<std::invalid_argument>(
        [&]() { board.set(0, 15); },
        "Reject invalid replacement"
    );

    check(
        board.get(0) == 5,
        "Rejected write preserves cell value"
    );

    check(
        board.getCellConflicts(0) == previousMask,
        "Rejected write preserves counters"
    );
}

// --------------------------------------------------
// Reference implementation
// --------------------------------------------------

std::uint8_t referenceConflicts(
    const Board& board,
    int index
) {
    int value = board.get(index);

    if (value == 0) {
        return Board::NO_CONFLICT;
    }

    int row = index / 9;
    int col = index % 9;

    std::uint8_t conflicts = Board::NO_CONFLICT;

    for (int i = 0; i < 81; ++i) {
        if (i == index || board.get(i) != value) {
            continue;
        }

        int otherRow = i / 9;
        int otherCol = i % 9;

        if (row == otherRow) {
            conflicts |= Board::ROW_CONFLICT;
        }

        if (col == otherCol) {
            conflicts |= Board::COLUMN_CONFLICT;
        }

        if (row / 3 == otherRow / 3 &&
            col / 3 == otherCol / 3) {
            conflicts |= Board::BOX_CONFLICT;
        }
    }

    return conflicts;
}

// --------------------------------------------------
// Randomized consistency test
// --------------------------------------------------

void testRandomUpdates() {
    Board board;

    std::mt19937 generator(42);

    std::uniform_int_distribution<int> indexDist(0, 80);
    std::uniform_int_distribution<int> valueDist(0, 9);

    constexpr int iterations = 10000;

    for (int step = 0; step < iterations; ++step) {
        int index = indexDist(generator);
        int value = valueDist(generator);

        board.set(index, value);

        if (board.get(index) != value) {
            check(
                false,
                "Random write mismatch at step " +
                    std::to_string(step)
            );

            return;
        }

        for (int i = 0; i < 81; ++i) {
            auto expected = referenceConflicts(board, i);
            auto actual = board.getCellConflicts(i);

            if (expected != actual ||
                board.isCellValid(i) != (expected == 0)) {
                check(
                    false,
                    "Random consistency mismatch at step " +
                        std::to_string(step) +
                        ", index " + std::to_string(i) +
                        ", expected " + std::to_string(expected) +
                        ", actual " + std::to_string(actual)
                );

                return;
            }
        }
    }

    check(true, "10,000 random updates match reference");
}

// --------------------------------------------------
// Main test runner
// --------------------------------------------------

int main() {
    std::cout << "\n=== BOARD TESTS ===\n\n";

    testInitialization();
    testGetSet();
    testInvalidArguments();

    testRowConflict();
    testColumnConflict();
    testBoxConflict();
    testAllConflictMasks();

    testRepeatedWrite();
    testClearCell();
    testReplaceValue();
    testMultipleDuplicates();
    testIndependentConflicts();

    testMaximumCount();
    testUnrelatedCells();
    testRejectedWrite();

    testRandomUpdates();

    std::cout << "\n=== TEST SUMMARY ===\n";
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';
    std::cout << "Total:  " << passed + failed << '\n';

    return failed == 0 ? 0 : 1;
}
