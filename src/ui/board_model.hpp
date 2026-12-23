#pragma once

#include "game.hpp"

#include <QAbstractListModel>

#include <array>

// Shows the 81 cells of a game to QML (row by row, 0 to 80).
//
// It keeps a copy of what is on screen. refresh() compares it with
// the game and only notifies the cells that are different.
class BoardModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Role {
        ValueRole = Qt::UserRole + 1,  // 0 if empty
        FixedRole,                     // Original clue
        NotesRole,                     // Bit 0 is digit 1
        ConflictRole
    };

    explicit BoardModel(QObject* parent = nullptr);

    // Without a game (nullptr) the board is empty.
    void refresh(const Game* game);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

private:
    struct Cell {
        int value = 0;
        bool fixed = false;
        int notes = 0;
        bool conflict = false;

        bool operator==(const Cell&) const = default;
    };

    static constexpr int CELL_COUNT = 81;

    std::array<Cell, CELL_COUNT> cells_{};

    static Cell readCell(const Game& game, int index);
};