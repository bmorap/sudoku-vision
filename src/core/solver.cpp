#include "solver.hpp"
#include <bitset>

std::array<std::uint8_t, 81> Solver::solve(
    const Board& input
) {
    if (input.getConflicts().any()) {
        return {};
    }

    Board workingBoard = input;

    if (!backtrack(workingBoard)) {
        return {};
    }

    std::array<std::uint8_t, 81> solution{};

    for (int index = 0; index < 81; ++index) {
        solution[index] = workingBoard.get(index);
    }

    return solution;
}

bool Solver::backtrack(Board& board) {
    int index = 0;

    while (index < 81 && board.get(index) != 0) {
        ++index;
    }

    if (index == 81) {
        return true;
    }

    const std::bitset<9> candidates =
        board.getCandidates(index);

    for (int digit = 0; digit < 9; ++digit) {
        if (!candidates.test(digit)) {
            continue;
        }

        board.set(index, digit + 1);

        if (backtrack(board)) {
            return true;
        }

        board.set(index, 0);
    }

    return false;
}
