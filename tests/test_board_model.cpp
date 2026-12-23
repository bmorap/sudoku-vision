#include "board_model.hpp"

#include <QAbstractItemModelTester>

#include <array>
#include <cstdint>
#include <exception>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>

int passed = 0;

void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }

    ++passed;
}

const std::array<std::uint8_t, 81> PUZZLE{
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

// A model that records which cells were notified.
struct Fixture {
    Game game{PUZZLE};
    BoardModel model;
    std::set<int> changed;

    // Qt's own checks: aborts if the model breaks its rules.
    QAbstractItemModelTester tester{
        &model,
        QAbstractItemModelTester::FailureReportingMode::Fatal
    };

    Fixture() {
        QObject::connect(
            &model, &QAbstractItemModel::dataChanged,
            [this](const QModelIndex& first, const QModelIndex& last) {
                for (int i = first.row(); i <= last.row(); ++i) {
                    changed.insert(i);
                }
            }
        );

        model.refresh(&game);
        changed.clear();
    }

    std::set<int> refresh() {
        changed.clear();
        model.refresh(&game);
        return changed;
    }

    int read(int cell, BoardModel::Role role) const {
        return model.data(model.index(cell), role).toInt();
    }
};

void testInitialBoard() {
    Fixture f;

    check(f.model.rowCount() == 81, "Incorrect number of cells");

    for (int i = 0; i < 81; ++i) {
        check(f.read(i, BoardModel::ValueRole) == PUZZLE[i] &&
              f.read(i, BoardModel::FixedRole) == (PUZZLE[i] != 0) &&
              f.read(i, BoardModel::NotesRole) == 0 &&
              f.read(i, BoardModel::ConflictRole) == 0,
              "Incorrect initial cell");
    }

    check(f.refresh().empty(), "Notified without changes");
    check(!f.model.data(QModelIndex(), BoardModel::ValueRole).isValid(),
          "Invalid index returned data");
}

void testNotesAndUndo() {
    Fixture f;

    f.game.toggleNote(2, 4);
    check(f.refresh() == std::set<int>{2}, "Incorrect note notice");
    check(f.read(2, BoardModel::NotesRole) == 0b1000,
          "Incorrect note mask");

    // The 4 in cell 3 also removes the note in cell 2 (same row).
    f.game.setValue(3, 4);
    check(f.read(3, BoardModel::ValueRole) == 0,
          "Model changed before refresh");

    // It also conflicts with the 4 in cell 66 (same column).
    check(f.refresh() == std::set<int>{2, 3, 66},
          "Incorrect move notice");
    check(f.read(2, BoardModel::NotesRole) == 0 &&
          f.read(3, BoardModel::ConflictRole) == 1 &&
          f.read(66, BoardModel::ConflictRole) == 1,
          "Incorrect cells after the move");

    f.game.undo();
    check(f.refresh() == std::set<int>{2, 3, 66},
          "Incorrect undo notice");
    check(f.read(2, BoardModel::NotesRole) == 0b1000 &&
          f.read(3, BoardModel::ValueRole) == 0 &&
          f.read(66, BoardModel::ConflictRole) == 0,
          "Incorrect cells after undo");
}

void testWithoutGame() {
    Fixture f;

    f.changed.clear();
    f.model.refresh(nullptr);

    check(f.changed.size() == 30, "Only the clues should change");
    check(f.model.rowCount() == 81 &&
          f.read(0, BoardModel::ValueRole) == 0 &&
          f.read(0, BoardModel::FixedRole) == 0,
          "Board is not empty");
}

int main() {
    try {
        testInitialBoard();
        testNotesAndUndo();
        testWithoutGame();
    } catch (const std::exception& error) {
        std::cerr << "FAILED: " << error.what() << '\n';
        return 1;
    }

    std::cout << "Board model tests passed: " << passed << '\n';
    return 0;
}