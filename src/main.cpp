
#include "core/board.hpp"
#include "core/solver.hpp"

#include <iostream>
#include <array>
#include <cstdint>

void printBoard(const std::array<std::uint8_t, 81>& cells) {
    for (int row = 0; row < 9; ++row) {
        if (row % 3 == 0) {
            std::cout << "+-------+-------+-------+\n";
        }

        for (int col = 0; col < 9; ++col) {
            if (col % 3 == 0) {
                std::cout << "| ";
            }

            int index = row * 9 + col;

            if (cells[index] == 0) {
                std::cout << ". ";
            } else {
                std::cout << static_cast<int>(cells[index]) << ' ';
            }
        }

        std::cout << "|\n";
    }

    std::cout << "+-------+-------+-------+\n";
}

int main() {
    const std::array<std::uint8_t, 81> puzzle{
        5, 3, 0, 0, 7, 0, 0, 0, 0,
        6, 0, 0, 1, 9, 5, 0, 0, 0,
        0, 9, 8, 0, 0, 0, 0, 6, 0,

        8, 0, 0, 0, 6, 0, 0, 0, 3,
        4, 0, 0, 8, 0, 3, 0, 0, 1,
        7, 0, 0, 0, 2, 0, 0, 0, 6,

        0, 6, 0, 0, 0, 0, 2, 8, 0,
        0, 0, 0, 4, 1, 9, 0, 0, 5,
        0, 0, 0, 0, 8, 0, 0, 7, 9
    };

    const std::array<std::uint8_t, 81> expected{
        5, 3, 4, 6, 7, 8, 9, 1, 2,
        6, 7, 2, 1, 9, 5, 3, 4, 8,
        1, 9, 8, 3, 4, 2, 5, 6, 7,

        8, 5, 9, 7, 6, 1, 4, 2, 3,
        4, 2, 6, 8, 5, 3, 7, 9, 1,
        7, 1, 3, 9, 2, 4, 8, 5, 6,

        9, 6, 1, 5, 3, 7, 2, 8, 4,
        2, 8, 7, 4, 1, 9, 6, 3, 5,
        3, 4, 5, 2, 8, 6, 1, 7, 9
    };

    Board board;

    for (int index = 0; index < 81; ++index) {
        board.set(index, puzzle[index]);
    }

    std::cout << "\n=== ORIGINAL SUDOKU ===\n\n";
    printBoard(puzzle);

    std::cout << "\nSolving Sudoku...\n";

    const std::array<std::uint8_t, 81> solution =
        Solver::solve(board);

    if (solution[0] == 0) {
        std::cout << "\nNo solution found.\n";
        return 1;
    }

    std::cout << "\n=== SOLUTION ===\n\n";
    printBoard(solution);

    bool originalPreserved = true;

    for (int index = 0; index < 81; ++index) {
        if (board.get(index) != puzzle[index]) {
            originalPreserved = false;
            break;
        }
    }

    bool correctSolution = (solution == expected);

    std::cout << "\n=== VERIFICATION ===\n\n";

    std::cout << "Solution matches expected: "
              << (correctSolution ? "YES" : "NO")
              << '\n';

    std::cout << "Original board preserved: "
              << (originalPreserved ? "YES" : "NO")
              << '\n';

    return (correctSolution && originalPreserved) ? 0 : 1;
}
