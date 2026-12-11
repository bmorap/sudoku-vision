#include "board.hpp"
#include <stdexcept>

std::uint8_t Board::get(int index) const {
    validateIndex(index);

    return cells_[index];
}

void Board::set(int index, int value) {
    validateIndex(index);

    if (value < 0 || value > 9) {
        throw std::invalid_argument(
            "Value must be in the range [0, 9]"
        );
    }

    if (cells_[index] == value) {
        return;
    }

    updateCounts(index, value);

    cells_[index] = static_cast<std::uint8_t>(value);
}

std::uint8_t Board::getCellConflicts(int index) const {
    validateIndex(index);

    int value = cells_[index];

    if (value == 0) {
        return NO_CONFLICT;
    }

    int digit = value - 1;

    std::uint8_t conflicts = NO_CONFLICT;

    if (rowCounts_[getRow(index)][digit] > 1) {
        conflicts |= ROW_CONFLICT;
    }

    if (colCounts_[getColumn(index)][digit] > 1) {
        conflicts |= COLUMN_CONFLICT;
    }

    if (boxCounts_[getBox(index)][digit] > 1) {
        conflicts |= BOX_CONFLICT;
    }

    return conflicts;
}

bool Board::isCellValid(int index) const {
    return getCellConflicts(index) == NO_CONFLICT;
}

std::bitset<81> Board::getConflicts() const {
    std::bitset<81> conflicts{};

    for (int index = 0; index < 81; ++index) {
        if (!isCellValid(index)) {
            conflicts.set(index);
        }
    }

    return conflicts;
}

std::bitset<9> Board::getCandidates(int index) const {
    validateIndex(index);

    std::bitset<9> candidates{};

    if (cells_[index] != 0) {
        return candidates;
    }

    int row = getRow(index);
    int col = getColumn(index);
    int box = getBox(index);

    for (int digit = 0; digit < 9; ++digit) {
        if (rowCounts_[row][digit] == 0 &&
            colCounts_[col][digit] == 0 &&
            boxCounts_[box][digit] == 0) {
            candidates.set(digit);
        }
    }

    return candidates;
}

void Board::updateCounts(int index, int newValue) {
    int oldValue = cells_[index];

    updateRegionCounts(
        rowCounts_[getRow(index)], oldValue, newValue
    );

    updateRegionCounts(
        colCounts_[getColumn(index)], oldValue, newValue
    );

    updateRegionCounts(
        boxCounts_[getBox(index)], oldValue, newValue
    );
}

void Board::updateRegionCounts(
    std::array<std::uint8_t, 9>& counts,
    int oldValue,
    int newValue
) {
    if (oldValue != 0) {
        --counts[oldValue - 1];
    }

    if (newValue != 0) {
        ++counts[newValue - 1];
    }
}

void Board::validateIndex(int index) {
    if (index < 0 || index >= 81) {
        throw std::out_of_range(
            "Index must be in the range [0, 80]"
        );
    }
}

int Board::getRow(int index) {
    return index / 9;
}

int Board::getColumn(int index) {
    return index % 9;
}

int Board::getBox(int index) {
    return (getRow(index) / 3) * 3
           + getColumn(index) / 3;
}
