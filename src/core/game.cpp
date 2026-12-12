#include "game.hpp"

#include <stdexcept>

// --------------------------------------------------
// Constructor
// --------------------------------------------------

Game::Game(
    const std::array<std::uint8_t, 81>& puzzle
)
{
    for (int index = 0; index < 81; ++index) {
        originalBoard_.set(index, puzzle[index]);
    }

    if (originalBoard_.getConflicts().any()) {
        throw std::invalid_argument(
            "Initial puzzle contains conflicts"
        );
    }

    reset();
}

// --------------------------------------------------
// Validation
// --------------------------------------------------

void Game::validateDigit(int value) {
    if (value < 1 || value > 9) {
        throw std::invalid_argument(
            "Digit must be between 1 and 9"
        );
    }
}

bool Game::beginMove(int index, bool canChange) {
    if (isFixed(index) || !canChange) {
        return false;
    }

    saveSnapshot();

    return true;
}

// --------------------------------------------------
// Queries
// --------------------------------------------------

const Board& Game::getBoard() const {
    return currentBoard_;
}

bool Game::isFixed(int index) const {
    return originalBoard_.get(index) != 0;
}

std::bitset<9> Game::getNotes(int index) const {
    return notes_.at(index);
}

bool Game::isSolved() const {
    for (int index = 0; index < 81; ++index) {
        if (currentBoard_.get(index) == 0) {
            return false;
        }
    }

    return currentBoard_.getConflicts().none();
}

// --------------------------------------------------
// History
// --------------------------------------------------

void Game::saveSnapshot() {
    if (historySize_ == HISTORY_CAPACITY) {
        for (std::size_t i = 1; i < HISTORY_CAPACITY; ++i) {
            history_[i - 1] = history_[i];
        }

        --historySize_;
    }

    history_[historySize_].board = currentBoard_;
    history_[historySize_].notes = notes_;

    ++historySize_;
}

bool Game::canUndo() const {
    return historySize_ > 0;
}

bool Game::undo() {
    if (!canUndo()) {
        return false;
    }

    --historySize_;

    const Snapshot& snapshot = history_[historySize_];

    currentBoard_ = snapshot.board;
    notes_ = snapshot.notes;

    return true;
}

// --------------------------------------------------
// Automatic note removal
// --------------------------------------------------

void Game::removeRelatedNotes(int index, int value) {
    const int row = index / 9;
    const int col = index % 9;

    const int bit = value - 1;

    // Remove notes from the same row.

    for (int c = 0; c < 9; ++c) {
        notes_[row * 9 + c].reset(bit);
    }

    // Remove notes from the same column.

    for (int r = 0; r < 9; ++r) {
        notes_[r * 9 + col].reset(bit);
    }

    // Find the top-left cell of the 3x3 box.

    const int boxRow = (row / 3) * 3;
    const int boxCol = (col / 3) * 3;

    // Remove notes from the same box.

    for (int r = boxRow; r < boxRow + 3; ++r) {
        for (int c = boxCol; c < boxCol + 3; ++c) {
            notes_[r * 9 + c].reset(bit);
        }
    }
}

// --------------------------------------------------
// Player actions
// --------------------------------------------------

bool Game::setValue(int index, int value) {
    validateDigit(value);

    if (!beginMove(index, currentBoard_.get(index) != value)) {
        return false;
    }

    currentBoard_.set(index, value);
    notes_[index].reset();
    removeRelatedNotes(index, value);

    return true;
}

bool Game::toggleNote(int index, int value) {
    validateDigit(value);

    if (!beginMove(index, currentBoard_.get(index) == 0)) {
        return false;
    }

    notes_[index].flip(value - 1);

    return true;
}

bool Game::erase(int index) {
    if (!beginMove(index, currentBoard_.get(index) != 0 ||
                         notes_[index].any())) {
        return false;
    }

    currentBoard_.set(index, 0);
    notes_[index].reset();

    return true;
}

// --------------------------------------------------
// Restart
// --------------------------------------------------

void Game::reset() {
    currentBoard_ = originalBoard_;

    notes_ = {};

    historySize_ = 0;
}
