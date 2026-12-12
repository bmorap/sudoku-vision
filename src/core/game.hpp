#pragma once

#include "board.hpp"

#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>

class Game {
public:

    // Initialization
    explicit Game(
        const std::array<std::uint8_t, 81>& puzzle
    );

    // Queries
    const Board& getBoard() const;

    bool isFixed(int index) const;

    std::bitset<9> getNotes(int index) const;

    bool isSolved() const;

    // Player actions
    bool setValue(int index, int value);

    bool toggleNote(int index, int value);

    bool erase(int index);

    // History
    bool canUndo() const;

    bool undo();

    // Restart
    void reset();

private:

    static constexpr std::size_t HISTORY_CAPACITY = 4;

    struct Snapshot {
        Board board;
        std::array<std::bitset<9>, 81> notes;
    };

    // Game state
    Board originalBoard_;

    Board currentBoard_;

    std::array<std::bitset<9>, 81> notes_{};

    // Undo history
    std::array<Snapshot, HISTORY_CAPACITY> history_{};

    std::size_t historySize_ = 0;

    // Internal operations
    void saveSnapshot();

    void removeRelatedNotes(int index, int value);

    static void validateDigit(int value);

    bool beginMove(int index, bool canChange);
};
