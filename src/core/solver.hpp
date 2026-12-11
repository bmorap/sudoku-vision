#pragma once

#include "board.hpp"
#include <array>
#include <cstdint>

class Solver {
public:
    static std::array<std::uint8_t, 81> solve(
        const Board& input
    );

private:
    static bool backtrack(Board& board);
};