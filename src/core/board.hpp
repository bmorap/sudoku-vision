
#pragma once

#include <array>
#include <cstdint>
#include <bitset>

class Board {
public:
    std::uint8_t get(int index) const;
    void set(int index, int value);

    static constexpr std::uint8_t NO_CONFLICT     = 0b000;
    static constexpr std::uint8_t ROW_CONFLICT    = 0b001;
    static constexpr std::uint8_t COLUMN_CONFLICT = 0b010;
    static constexpr std::uint8_t BOX_CONFLICT    = 0b100;

    std::uint8_t getCellConflicts(int index) const;
    bool isCellValid(int index) const;
    std::bitset<81> getConflicts() const;
    std::bitset<9> getCandidates(int index) const;

private:
    std::array<std::uint8_t, 81> cells_{};

    std::array<std::array<std::uint8_t, 9>, 9> rowCounts_{};
    std::array<std::array<std::uint8_t, 9>, 9> colCounts_{};
    std::array<std::array<std::uint8_t, 9>, 9> boxCounts_{};

    static void validateIndex(int index);

    static int getRow(int index);
    static int getColumn(int index);
    static int getBox(int index);

    void updateCounts(int index, int newValue);

    static void updateRegionCounts(
        std::array<std::uint8_t, 9>& counts,
        int oldValue,
        int newValue
    );
};
