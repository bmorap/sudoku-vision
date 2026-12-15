
#include "game.hpp"

#include <array>
#include <bitset>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

using Grid = std::array<std::uint8_t, 81>;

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

template <typename Exception, typename Function>
void checkThrows(
    Function function,
    const std::string& message
) {
    try {
        function();

        check(false, message + ": no exception thrown");

    } catch (const Exception&) {
        check(true, message);

    } catch (...) {
        check(false, message + ": wrong exception type");
    }
}

Grid parseGrid(const std::string& text) {
    if (text.size() != 81) {
        throw std::invalid_argument("Invalid grid length");
    }

    Grid grid{};

    for (int i = 0; i < 81; ++i) {
        if (text[i] < '0' || text[i] > '9') {
            throw std::invalid_argument("Invalid grid digit");
        }

        grid[i] = static_cast<std::uint8_t>(
            text[i] - '0'
        );
    }

    return grid;
}

const Grid PUZZLE = parseGrid(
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

const Grid SOLUTION = parseGrid(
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

// --------------------------------------------------
// Observable state
// --------------------------------------------------

struct ObservedState {
    Grid values{};

    std::array<std::bitset<9>, 81> notes{};

    std::array<std::bitset<9>, 81> candidates{};

    std::array<std::uint8_t, 81> cellConflicts{};

    std::bitset<81> conflicts{};

    std::bitset<81> fixedCells{};

    bool solved = false;

    bool operator==(const ObservedState&) const = default;
};

ObservedState captureState(const Game& game) {
    ObservedState state;

    const Board& board = game.getBoard();

    for (int i = 0; i < 81; ++i) {
        state.values[i] = board.get(i);
        state.notes[i] = game.getNotes(i);
        state.candidates[i] = board.getCandidates(i);
        state.cellConflicts[i] = board.getCellConflicts(i);
        state.fixedCells[i] = game.isFixed(i);
    }

    state.conflicts = board.getConflicts();
    state.solved = game.isSolved();

    return state;
}

// --------------------------------------------------
// Initialization
// --------------------------------------------------

void testInitialization() {
    Game game(PUZZLE);

    const Board& board = game.getBoard();

    for (int i = 0; i < 81; ++i) {
        check(
            board.get(i) == PUZZLE[i],
            "Initial value at " + std::to_string(i)
        );

        check(
            game.isFixed(i) == (PUZZLE[i] != 0),
            "Fixed status at " + std::to_string(i)
        );

        check(
            game.getNotes(i).none(),
            "Initial notes empty at " + std::to_string(i)
        );
    }

    check(
        board.getConflicts().none(),
        "Initial board has no conflicts"
    );

    check(
        !game.canUndo(),
        "Initial history is empty"
    );

    check(
        !game.undo(),
        "Cannot undo initial state"
    );

    check(
        !game.isSolved(),
        "Incomplete initial puzzle is not solved"
    );
}

// --------------------------------------------------
// Fixed-cell protection
// --------------------------------------------------

void testFixedCells() {
    Game game(PUZZLE);

    const ObservedState before = captureState(game);

    check(
        !game.setValue(0, 9),
        "Cannot replace a fixed value"
    );

    check(
        !game.setValue(0, 5),
        "Cannot write the same fixed value"
    );

    check(
        !game.toggleNote(0, 2),
        "Cannot add notes to a fixed cell"
    );

    check(
        !game.erase(0),
        "Cannot erase a fixed cell"
    );

    check(
        captureState(game) == before,
        "Rejected actions preserve complete state"
    );

    check(
        !game.canUndo(),
        "Rejected fixed-cell actions do not consume history"
    );
}

// --------------------------------------------------
// Player values
// --------------------------------------------------

void testSetValue() {
    Game game(PUZZLE);

    check(
        game.setValue(2, 4),
        "Insert a value into an empty cell"
    );

    check(
        game.getBoard().get(2) == 4,
        "Inserted value is stored"
    );

    check(
        !game.isFixed(2),
        "Player value does not become fixed"
    );

    check(
        game.setValue(2, 2),
        "Replace an existing player value"
    );

    check(
        game.getBoard().get(2) == 2,
        "Replacement value is stored"
    );

    check(
        !game.setValue(2, 2),
        "Identical value is rejected as no change"
    );

    check(
        game.undo(),
        "Undo replacement"
    );

    check(
        game.getBoard().get(2) == 4,
        "Replacement undo restores previous value"
    );

    check(
        game.undo(),
        "Undo first insertion"
    );

    check(
        game.getBoard().get(2) == 0,
        "Insertion undo restores empty cell"
    );

    check(
        !game.canUndo(),
        "Identical write did not consume history"
    );
}

// --------------------------------------------------
// Conflicting values
// --------------------------------------------------

void testConflicts() {
    Game game(PUZZLE);

    const ObservedState before = captureState(game);

    // Cell 0 already contains a fixed 5.
    // Inserting another 5 at index 2 creates
    // a row conflict and a box conflict.

    check(
        game.setValue(2, 5),
        "Conflicting player values are allowed"
    );

    const Board& board = game.getBoard();

    check(
        !board.isCellValid(2),
        "Player conflict is detected"
    );

    check(
        !board.isCellValid(0),
        "Related fixed-cell conflict is detected"
    );

    check(
        board.getConflicts().test(2),
        "Player cell appears in global conflicts"
    );

    check(
        board.getConflicts().test(0),
        "Fixed cell appears in global conflicts"
    );

    check(
        !game.isSolved(),
        "Conflicting board is not solved"
    );

    check(
        game.undo(),
        "Undo conflicting value"
    );

    check(
        captureState(game) == before,
        "Undo restores values, conflicts and candidates"
    );
}

// --------------------------------------------------
// Manual notes
// --------------------------------------------------

void testToggleNotes() {
    Game game(PUZZLE);

    check(
        game.toggleNote(2, 1),
        "Activate note 1"
    );

    check(
        game.getNotes(2).test(0),
        "Note 1 corresponds to bit 0"
    );

    check(
        game.toggleNote(2, 9),
        "Activate note 9"
    );

    check(
        game.getNotes(2).test(8),
        "Note 9 corresponds to bit 8"
    );

    check(
        game.getNotes(2).count() == 2,
        "Multiple notes can coexist"
    );

    check(
        game.toggleNote(2, 1),
        "Deactivate note 1"
    );

    check(
        !game.getNotes(2).test(0),
        "Toggle clears an existing note"
    );

    check(
        game.getNotes(2).test(8),
        "Other notes remain unchanged"
    );

    check(
        game.getBoard().get(2) == 0,
        "Notes do not modify board values"
    );

    check(
        game.getBoard().getConflicts().none(),
        "Notes do not create board conflicts"
    );

    // Notes are intentionally unrestricted.
    // Digit 5 is already present in the same row.

    check(
        !game.getBoard().getCandidates(2).test(4),
        "Digit 5 is not a legal candidate"
    );

    check(
        game.toggleNote(2, 5),
        "Mathematically invalid notes are allowed"
    );

    check(
        game.getNotes(2).test(4),
        "Invalid candidate is stored as a manual note"
    );
}

// --------------------------------------------------
// Notes in occupied cells
// --------------------------------------------------

void testOccupiedCells() {
    Game game(PUZZLE);

    check(
        game.toggleNote(2, 1),
        "Create a note before inserting a value"
    );

    check(
        game.toggleNote(2, 4),
        "Create a second note"
    );

    check(
        game.setValue(2, 4),
        "Insert value into a cell containing notes"
    );

    check(
        game.getNotes(2).none(),
        "Inserting a value clears all local notes"
    );

    const ObservedState before = captureState(game);

    check(
        !game.toggleNote(2, 7),
        "Cannot add notes to an occupied cell"
    );

    check(
        captureState(game) == before,
        "Rejected note action preserves state"
    );

    check(
        game.undo(),
        "Undo insertion over notes"
    );

    check(
        game.getBoard().get(2) == 0,
        "Undo restores empty value"
    );

    check(
        game.getNotes(2).test(0) &&
        game.getNotes(2).test(3),
        "Undo restores all original local notes"
    );
}

// --------------------------------------------------
// Independent related-cell calculation
// --------------------------------------------------

bool areRelated(int first, int second) {
    const int firstRow = first / 9;
    const int firstCol = first % 9;

    const int secondRow = second / 9;
    const int secondCol = second % 9;

    return
        firstRow == secondRow ||
        firstCol == secondCol ||
        (
            firstRow / 3 == secondRow / 3 &&
            firstCol / 3 == secondCol / 3
        );
}

// --------------------------------------------------
// Automatic note removal
// --------------------------------------------------

void testAutomaticNoteRemoval() {
    // Test every possible source cell.
    // Covers corners, edges and central cells.

    for (int target = 0; target < 81; ++target) {
        Game game(Grid{});

        // Every cell starts with notes 2, 5 and 8.

        for (int i = 0; i < 81; ++i) {
            game.toggleNote(i, 2);
            game.toggleNote(i, 5);
            game.toggleNote(i, 8);
        }

        const ObservedState before = captureState(game);

        check(
            game.setValue(target, 5),
            "Insert value at target " +
                std::to_string(target)
        );

        bool correctNotes = true;
        int removedRelatedNotes = 0;

        for (int i = 0; i < 81; ++i) {
            std::bitset<9> expected = before.notes[i];

            if (i == target) {
                expected.reset();

            } else if (areRelated(target, i)) {
                expected.reset(4);
                ++removedRelatedNotes;
            }

            if (game.getNotes(i) != expected) {
                correctNotes = false;
            }
        }

        check(
            removedRelatedNotes == 20,
            "Reference identifies exactly 20 peers"
        );

        check(
            correctNotes,
            "Automatic note removal at target " +
                std::to_string(target)
        );

        check(
            game.getBoard().get(target) == 5,
            "Target value is preserved"
        );

        check(
            game.undo(),
            "Undo automatic note removal"
        );

        check(
            captureState(game) == before,
            "Complete state restored at target " +
                std::to_string(target)
        );
    }
}

// --------------------------------------------------
// Erasing values and notes
// --------------------------------------------------

void testErase() {
    Game game(PUZZLE);

    check(
        !game.erase(2),
        "Erasing an empty cell changes nothing"
    );

    check(
        !game.canUndo(),
        "Empty erase does not consume history"
    );

    game.toggleNote(2, 1);
    game.toggleNote(2, 4);
    game.toggleNote(2, 9);

    const ObservedState before = captureState(game);

    check(
        game.erase(2),
        "Erase cell containing notes"
    );

    check(
        game.getNotes(2).none(),
        "Erase clears all notes"
    );

    check(
        game.getBoard().get(2) == 0,
        "Erased cell has zero value"
    );

    check(
        game.undo(),
        "Undo note erasure"
    );

    check(
        captureState(game) == before,
        "Undo restores erased notes"
    );

    check(
        game.setValue(2, 4),
        "Insert value before erasing"
    );

    check(
        game.erase(2),
        "Erase player value"
    );

    check(
        game.getBoard().get(2) == 0,
        "Player value is removed"
    );

    check(
        game.getNotes(2).none(),
        "Erasing value does not regenerate notes"
    );

    check(
        game.undo(),
        "Undo value erasure"
    );

    check(
        game.getBoard().get(2) == 4,
        "Undo restores erased number"
    );
}

// --------------------------------------------------
// Notes must not regenerate automatically
// --------------------------------------------------

void testNoAutomaticNoteRecovery() {
    Game game(Grid{});

    // Two neighboring cells.

    game.toggleNote(1, 5);
    game.toggleNote(1, 8);

    const ObservedState before = captureState(game);

    check(
        game.setValue(0, 5),
        "Insert value affecting neighboring notes"
    );

    check(
        !game.getNotes(1).test(4),
        "Related note 5 is removed"
    );

    check(
        game.getNotes(1).test(7),
        "Unrelated digit 8 remains"
    );

    check(
        game.erase(0),
        "Erase the inserted value"
    );

    check(
        !game.getNotes(1).test(4),
        "Erasing does not restore neighboring note"
    );

    check(
        game.undo(),
        "Undo erase"
    );

    check(
        game.getBoard().get(0) == 5,
        "First undo restores inserted value"
    );

    check(
        game.undo(),
        "Undo original insertion"
    );

    check(
        captureState(game) == before,
        "Second undo restores original notes"
    );
}

// --------------------------------------------------
// Replacing values and related notes
// --------------------------------------------------

void testReplacementNotes() {
    Game game(Grid{});

    game.toggleNote(1, 5);
    game.toggleNote(1, 7);
    game.toggleNote(1, 9);

    game.setValue(0, 5);

    const ObservedState before = captureState(game);

    check(
        game.setValue(0, 7),
        "Replace value with a new digit"
    );

    check(
        !game.getNotes(1).test(4),
        "Old digit note is not regenerated"
    );

    check(
        !game.getNotes(1).test(6),
        "New digit note is removed"
    );

    check(
        game.getNotes(1).test(8),
        "Other digit remains untouched"
    );

    check(
        game.undo(),
        "Undo replacement"
    );

    check(
        captureState(game) == before,
        "Undo restores state before replacement"
    );
}

// --------------------------------------------------
// History capacity
// --------------------------------------------------

void testHistoryCapacity() {
    Game game(Grid{});

    std::array<ObservedState, 6> states{};

    states[0] = captureState(game);

    // Five moves, but only four can be undone.

    for (int value = 1; value <= 5; ++value) {
        check(
            game.setValue(0, value),
            "History test move " +
                std::to_string(value)
        );

        states[value] = captureState(game);
    }

    check(
        game.canUndo(),
        "History is available after five moves"
    );

    for (int expected = 4; expected >= 1; --expected) {
        check(
            game.undo(),
            "Undo within history capacity"
        );

        check(
            captureState(game) == states[expected],
            "Undo restores expected historical state"
        );
    }

    check(
        game.getBoard().get(0) == 1,
        "Oldest retained state is correct"
    );

    check(
        !game.canUndo(),
        "History exhausted after four undos"
    );

    check(
        !game.undo(),
        "Fifth undo is rejected"
    );

    check(
        captureState(game) == states[1],
        "Rejected undo does not modify state"
    );
}

// --------------------------------------------------
// New moves after undo
// --------------------------------------------------

void testHistoryAfterUndo() {
    Game game(Grid{});

    const ObservedState initial = captureState(game);

    game.setValue(0, 1);

    const ObservedState first = captureState(game);

    game.setValue(0, 2);
    game.setValue(0, 3);

    check(
        game.undo(),
        "Undo third move"
    );

    check(
        game.undo(),
        "Undo second move"
    );

    check(
        captureState(game) == first,
        "State after two undos is correct"
    );

    check(
        game.setValue(0, 9),
        "New move after undo"
    );

    check(
        game.undo(),
        "Undo newly inserted move"
    );

    check(
        captureState(game) == first,
        "New move undo restores correct state"
    );

    check(
        game.undo(),
        "Undo remaining original move"
    );

    check(
        captureState(game) == initial,
        "Initial state restored"
    );

    check(
        !game.canUndo(),
        "Discarded history is not accessible"
    );
}

// --------------------------------------------------
// Rejected operations and history
// --------------------------------------------------

void testRejectedMoves() {
    Game game(PUZZLE);

    const ObservedState initial = captureState(game);

    game.setValue(2, 4);

    const ObservedState first = captureState(game);

    game.setValue(2, 2);
    game.setValue(2, 3);
    game.setValue(2, 7);

    const ObservedState before = captureState(game);

    for (int i = 0; i < 10; ++i) {
        check(
            !game.setValue(2, 7),
            "Identical write rejected"
        );

        check(
            !game.setValue(0, 9),
            "Fixed-cell write rejected"
        );

        check(
            !game.toggleNote(2, 5),
            "Occupied-cell note rejected"
        );

        check(
            !game.erase(3),
            "Empty-cell erase rejected"
        );
    }

    check(
        captureState(game) == before,
        "Rejected moves preserve complete state"
    );

    check(game.undo(), "First valid undo");
    check(game.undo(), "Second valid undo");
    check(game.undo(), "Third valid undo");

    check(
        captureState(game) == first,
        "First valid move is still in history"
    );

    check(game.undo(), "Fourth valid undo");

    check(
        captureState(game) == initial,
        "Rejected moves did not discard history"
    );

    check(
        !game.canUndo(),
        "Only valid moves were recorded"
    );
}

// --------------------------------------------------
// Restart
// --------------------------------------------------

void testReset() {
    Game game(PUZZLE);

    const ObservedState initial = captureState(game);

    game.setValue(2, 5);
    game.toggleNote(3, 1);
    game.toggleNote(3, 7);
    game.setValue(5, 9);

    check(
        game.canUndo(),
        "History exists before reset"
    );

    game.reset();

    check(
        captureState(game) == initial,
        "Reset restores complete original state"
    );

    check(
        !game.canUndo(),
        "Reset clears undo history"
    );

    check(
        !game.undo(),
        "Cannot undo reset"
    );

    game.reset();

    check(
        captureState(game) == initial,
        "Repeated reset preserves initial state"
    );

    check(
        game.setValue(2, 4),
        "Game accepts new moves after reset"
    );

    check(
        game.undo(),
        "New moves can be undone after reset"
    );

    check(
        captureState(game) == initial,
        "Undo after reset restores original state"
    );
}

// --------------------------------------------------
// Victory condition
// --------------------------------------------------

void testVictory() {
    Game game(PUZZLE);

    check(
        !game.isSolved(),
        "Incomplete puzzle is not solved"
    );

    // Fill only the editable cells.

    for (int i = 0; i < 81; ++i) {
        if (!game.isFixed(i)) {
            game.setValue(i, SOLUTION[i]);
        }
    }

    check(
        game.isSolved(),
        "Completed valid puzzle is solved"
    );

    check(
        game.getBoard().getConflicts().none(),
        "Solved board has no conflicts"
    );

    check(
        game.undo(),
        "Undo final winning move"
    );

    check(
        !game.isSolved(),
        "Undo removes solved status"
    );

    game.setValue(78, SOLUTION[78]);

    check(
        game.isSolved(),
        "Restoring final move restores victory"
    );

    game.setValue(2, 5);

    check(
        !game.isSolved(),
        "Full board with conflicts is not solved"
    );

    check(
        game.undo(),
        "Undo conflicting replacement"
    );

    check(
        game.isSolved(),
        "Undo restores solved status"
    );

    game.reset();

    check(
        !game.isSolved(),
        "Reset removes solved status"
    );

    Game solvedGame(SOLUTION);

    check(
        solvedGame.isSolved(),
        "Initially solved board is recognized"
    );
}

// --------------------------------------------------
// Multiple valid solutions
// --------------------------------------------------

void testAlternativeSolutions() {
    // Remove every occurrence of digits 1 and 2.
    // Swapping those digits produces a different
    // valid solution while preserving all clues.

    Grid puzzle = SOLUTION;
    Grid alternative = SOLUTION;

    for (int i = 0; i < 81; ++i) {
        if (SOLUTION[i] == 1) {
            puzzle[i] = 0;
            alternative[i] = 2;

        } else if (SOLUTION[i] == 2) {
            puzzle[i] = 0;
            alternative[i] = 1;
        }
    }

    check(
        alternative != SOLUTION,
        "Alternative solution is different"
    );

    Game firstGame(puzzle);
    Game secondGame(puzzle);

    for (int i = 0; i < 81; ++i) {
        if (puzzle[i] == 0) {
            firstGame.setValue(i, SOLUTION[i]);
            secondGame.setValue(i, alternative[i]);
        }
    }

    check(
        firstGame.isSolved(),
        "First valid solution is accepted"
    );

    check(
        secondGame.isSolved(),
        "Alternative valid solution is accepted"
    );
}

// --------------------------------------------------
// Invalid arguments
// --------------------------------------------------

void testInvalidArguments() {
    Game game(PUZZLE);

    const ObservedState initial = captureState(game);

    for (int index : {-1, 81}) {
        checkThrows<std::out_of_range>(
            [&]() { game.isFixed(index); },
            "isFixed rejects invalid index"
        );

        checkThrows<std::out_of_range>(
            [&]() { game.getNotes(index); },
            "getNotes rejects invalid index"
        );

        checkThrows<std::out_of_range>(
            [&]() { game.setValue(index, 5); },
            "setValue rejects invalid index"
        );

        checkThrows<std::out_of_range>(
            [&]() { game.toggleNote(index, 5); },
            "toggleNote rejects invalid index"
        );

        checkThrows<std::out_of_range>(
            [&]() { game.erase(index); },
            "erase rejects invalid index"
        );
    }

    for (int value : {-1, 0, 10, 255}) {
        checkThrows<std::invalid_argument>(
            [&]() { game.setValue(2, value); },
            "setValue rejects invalid digit"
        );

        checkThrows<std::invalid_argument>(
            [&]() { game.toggleNote(2, value); },
            "toggleNote rejects invalid digit"
        );
    }

    check(
        captureState(game) == initial,
        "Invalid arguments preserve state"
    );

    check(
        !game.canUndo(),
        "Invalid arguments do not consume history"
    );
}

// --------------------------------------------------
// Invalid initial puzzles
// --------------------------------------------------

void testInvalidPuzzles() {
    Grid invalidDigit{};
    invalidDigit[0] = 10;

    checkThrows<std::invalid_argument>(
        [&]() { Game game(invalidDigit); },
        "Constructor rejects invalid digit"
    );

    Grid rowConflict{};
    rowConflict[0] = 5;
    rowConflict[8] = 5;

    checkThrows<std::invalid_argument>(
        [&]() { Game game(rowConflict); },
        "Constructor rejects row conflict"
    );

    Grid columnConflict{};
    columnConflict[0] = 5;
    columnConflict[72] = 5;

    checkThrows<std::invalid_argument>(
        [&]() { Game game(columnConflict); },
        "Constructor rejects column conflict"
    );

    Grid boxConflict{};
    boxConflict[0] = 5;
    boxConflict[10] = 5;

    checkThrows<std::invalid_argument>(
        [&]() { Game game(boxConflict); },
        "Constructor rejects box conflict"
    );
}

// --------------------------------------------------
// Test runner
// --------------------------------------------------

void runTest(
    const std::string& name,
    void (*test)()
) {
    const int previousPassed = passed;
    const int previousFailed = failed;

    try {
        test();

    } catch (const std::exception& error) {
        check(
            false,
            name + ": unexpected exception: " +
                error.what()
        );

    } catch (...) {
        check(
            false,
            name + ": unknown exception"
        );
    }

    const int testPassed = passed - previousPassed;
    const int testFailed = failed - previousFailed;

    std::cout
        << (testFailed == 0 ? "[PASS] " : "[FAIL] ")
        << name
        << " | Passed: " << testPassed
        << " | Failed: " << testFailed
        << '\n';
}

// --------------------------------------------------
// State export and restoration
// --------------------------------------------------

void testStateRoundTrip() {
    Game game(PUZZLE);

    // Initial state without history.
    const ObservedState initial = captureState(game);

    const Game::State initialState = game.exportState();

    check(
        initialState.original == PUZZLE,
        "Export preserves original puzzle"
    );

    check(
        initialState.historySize == 0,
        "Initial exported history is empty"
    );

    Game initialRestored = Game::fromState(initialState);

    check(
        captureState(initialRestored) == initial,
        "Initial state round trip"
    );

    check(
        !initialRestored.canUndo(),
        "Restored initial history is empty"
    );

    // Create a partial history with conflicts and notes.
    check(game.setValue(2, 5), "Create player conflict");
    check(game.toggleNote(3, 5), "Create unrestricted note");
    check(game.toggleNote(3, 9), "Create additional note");

    const ObservedState before = captureState(game);

    const Game::State saved = game.exportState();

    check(
        saved.original == PUZZLE,
        "Original puzzle remains unchanged"
    );

    check(
        saved.current.cells == before.values,
        "Export preserves current values"
    );

    check(
        saved.current.notes == before.notes,
        "Export preserves current notes"
    );

    check(
        saved.historySize == 3,
        "Export preserves partial history size"
    );

    check(
        captureState(game) == before,
        "Export does not modify original game"
    );

    Game restored = Game::fromState(saved);

    check(
        captureState(restored) == before,
        "Restored game matches original observable state"
    );

    check(
        restored.getBoard().getConflicts().any(),
        "Player conflicts survive restoration"
    );

    check(
        restored.getNotes(3).test(4),
        "Invalid candidate survives as manual note"
    );

    check(
        restored.canUndo(),
        "Partial history survives restoration"
    );

    // Verify independence of both Game objects.
    restored.erase(2);

    check(
        captureState(game) == before,
        "Restored game is independent of original"
    );
}

// --------------------------------------------------
// Restored undo history
// --------------------------------------------------

void testRestoredHistory() {
    Game game(PUZZLE);

    std::array<ObservedState, 6> states{};

    states[0] = captureState(game);

    check(game.toggleNote(3, 5), "History move 1");
    states[1] = captureState(game);

    check(game.setValue(2, 5), "History move 2");
    states[2] = captureState(game);

    check(game.toggleNote(3, 5), "History move 3");
    states[3] = captureState(game);

    check(game.setValue(5, 9), "History move 4");
    states[4] = captureState(game);

    check(game.erase(5), "History move 5");
    states[5] = captureState(game);

    const Game::State saved = game.exportState();

    check(
        saved.historySize == 4,
        "Exported history respects capacity"
    );

    // Verify exported snapshots against recorded states.
    for (std::size_t i = 0; i < 4; ++i) {
        check(
            saved.history[i].cells == states[i + 1].values,
            "Exported historical values at " +
                std::to_string(i)
        );

        check(
            saved.history[i].notes == states[i + 1].notes,
            "Exported historical notes at " +
                std::to_string(i)
        );
    }

    Game restored = Game::fromState(saved);

    check(
        captureState(restored) == states[5],
        "Restored current state is correct"
    );

    for (int expected = 4; expected >= 1; --expected) {
        check(
            restored.canUndo(),
            "Restored history is available"
        );

        check(
            restored.undo(),
            "Undo after restoration"
        );

        check(
            captureState(restored) == states[expected],
            "Restored historical state " +
                std::to_string(expected)
        );
    }

    check(
        !restored.canUndo(),
        "Restored history exhausted after four undos"
    );

    check(
        !restored.undo(),
        "Fifth undo is rejected after restoration"
    );

    check(
        captureState(restored) == states[1],
        "Oldest retained state is correct"
    );

    check(
        captureState(game) == states[5],
        "Restored undo does not modify original game"
    );
}

// --------------------------------------------------
// Player actions after restoration
// --------------------------------------------------

void testRestoredGameActions() {
    Game game(PUZZLE);

    const ObservedState initial = captureState(game);

    game.setValue(2, 5);
    game.toggleNote(3, 7);

    Game restored = Game::fromState(game.exportState());

    const ObservedState before = captureState(restored);

    check(
        !restored.setValue(0, 9),
        "Fixed cells remain protected after restoration"
    );

    check(
        captureState(restored) == before,
        "Rejected action preserves restored state"
    );

    check(
        restored.setValue(2, 4),
        "Restored game accepts replacement"
    );

    check(
        restored.getBoard().getConflicts().none(),
        "Restored counters update correctly"
    );

    check(
        restored.undo(),
        "New move can be undone after restoration"
    );

    check(
        captureState(restored) == before,
        "Undo restores previous restored state"
    );

    // Complete the restored puzzle.
    for (int i = 0; i < 81; ++i) {
        if (!restored.isFixed(i)) {
            restored.setValue(i, SOLUTION[i]);
        }
    }

    check(
        restored.isSolved(),
        "Restored game can be completed"
    );

    const ObservedState solved = captureState(restored);

    Game solvedRestored =
        Game::fromState(restored.exportState());

    check(
        solvedRestored.isSolved(),
        "Victory survives state restoration"
    );

    check(
        captureState(solvedRestored) == solved,
        "Solved state survives restoration"
    );

    check(
        solvedRestored.undo(),
        "Winning move can be undone after restoration"
    );

    check(
        !solvedRestored.isSolved(),
        "Undo removes restored victory"
    );

    solvedRestored.reset();

    check(
        captureState(solvedRestored) == initial,
        "Reset restores original puzzle after restoration"
    );

    check(
        !solvedRestored.canUndo(),
        "Reset clears restored history"
    );
}

// --------------------------------------------------
// Invalid saved states
// --------------------------------------------------

void testInvalidSavedStates() {
    Game game(PUZZLE);

    game.setValue(2, 4);
    game.toggleNote(3, 7);

    const Game::State valid = game.exportState();

    Game::State invalid = valid;

    // Invalid history size.
    invalid.historySize = 5;

    checkThrows<std::invalid_argument>(
        [&]() { Game::fromState(invalid); },
        "Reject excessive saved history size"
    );

    // Invalid original puzzle.
    invalid = valid;
    invalid.original[1] = 5;

    checkThrows<std::invalid_argument>(
        [&]() { Game::fromState(invalid); },
        "Reject conflicting original puzzle"
    );

    invalid = valid;
    invalid.original[2] = 10;

    checkThrows<std::invalid_argument>(
        [&]() { Game::fromState(invalid); },
        "Reject invalid original digit"
    );

    // Invalid current value.
    invalid = valid;
    invalid.current.cells[2] = 10;

    checkThrows<std::invalid_argument>(
        [&]() { Game::fromState(invalid); },
        "Reject invalid saved cell value"
    );

    // Modified fixed cell.
    invalid = valid;
    invalid.current.cells[0] = 9;

    checkThrows<std::invalid_argument>(
        [&]() { Game::fromState(invalid); },
        "Reject modified saved fixed cell"
    );

    // Erased fixed cell.
    invalid = valid;
    invalid.current.cells[0] = 0;

    checkThrows<std::invalid_argument>(
        [&]() { Game::fromState(invalid); },
        "Reject erased saved fixed cell"
    );

    // Notes in occupied cell.
    invalid = valid;
    invalid.current.notes[2].set(0);

    checkThrows<std::invalid_argument>(
        [&]() { Game::fromState(invalid); },
        "Reject saved notes in occupied cell"
    );

    // Notes in fixed cell.
    invalid = valid;
    invalid.current.notes[0].set(0);

    checkThrows<std::invalid_argument>(
        [&]() { Game::fromState(invalid); },
        "Reject saved notes in fixed cell"
    );

    // Invalid historical value.
    invalid = valid;
    invalid.history[0].cells[2] = 10;

    checkThrows<std::invalid_argument>(
        [&]() { Game::fromState(invalid); },
        "Reject invalid historical digit"
    );

    // Modified historical fixed cell.
    invalid = valid;
    invalid.history[0].cells[0] = 9;

    checkThrows<std::invalid_argument>(
        [&]() { Game::fromState(invalid); },
        "Reject modified historical fixed cell"
    );

    // Invalid historical notes.
    invalid = valid;
    invalid.history[0].notes[0].set(0);

    checkThrows<std::invalid_argument>(
        [&]() { Game::fromState(invalid); },
        "Reject historical notes in occupied cell"
    );
}


// --------------------------------------------------
// Main
// --------------------------------------------------

int main() {
    std::cout << "\n=== SUDOKU GAME TESTS ===\n\n";

    runTest("Initialization", testInitialization);
    runTest("Fixed-cell protection", testFixedCells);
    runTest("Player values", testSetValue);
    runTest("Conflict detection", testConflicts);
    runTest("Manual notes", testToggleNotes);
    runTest("Occupied cells", testOccupiedCells);
    runTest("Automatic note removal", testAutomaticNoteRemoval);
    runTest("Erase", testErase);
    runTest("No automatic note recovery", testNoAutomaticNoteRecovery);
    runTest("Replacement notes", testReplacementNotes);
    runTest("History capacity", testHistoryCapacity);
    runTest("New moves after undo", testHistoryAfterUndo);
    runTest("Rejected moves", testRejectedMoves);
    runTest("Restart", testReset);
    runTest("Victory condition", testVictory);
    runTest("Alternative solutions", testAlternativeSolutions);
    runTest("Invalid arguments", testInvalidArguments);
    runTest("Invalid initial puzzles", testInvalidPuzzles);
    runTest("State round trip", testStateRoundTrip);
    runTest("Restored history", testRestoredHistory);
    runTest("Restored game actions", testRestoredGameActions);
    runTest("Invalid saved states", testInvalidSavedStates);

    std::cout << "\n=== TEST SUMMARY ===\n\n";

    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';
    std::cout << "Total:  " << passed + failed << '\n';

    return failed == 0 ? 0 : 1;
}