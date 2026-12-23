#include "board_model.hpp"

BoardModel::BoardModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

// --------------------------------------------------
// Update
// --------------------------------------------------

BoardModel::Cell BoardModel::readCell(const Game& game, int index) {
    const Board& board = game.getBoard();

    return Cell{
        board.get(index),
        game.isFixed(index),
        static_cast<int>(game.getNotes(index).to_ulong()),
        !board.isCellValid(index)
    };
}

void BoardModel::refresh(const Game* game) {
    for (int i = 0; i < CELL_COUNT; ++i) {
        const Cell current = game ? readCell(*game, i) : Cell{};

        if (cells_[i] == current) {
            continue;
        }

        cells_[i] = current;

        const QModelIndex changed = index(i);
        emit dataChanged(changed, changed);
    }
}

// --------------------------------------------------
// Functions that Qt calls
// --------------------------------------------------

int BoardModel::rowCount(const QModelIndex& parent) const {
    // A list has no children: only the root has rows.
    return parent.isValid() ? 0 : CELL_COUNT;
}

QVariant BoardModel::data(const QModelIndex& index, int role) const {
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }

    const Cell& cell = cells_[index.row()];

    switch (role) {
        case ValueRole:    return cell.value;
        case FixedRole:    return cell.fixed;
        case NotesRole:    return cell.notes;
        case ConflictRole: return cell.conflict;
    }

    return {};
}

QHash<int, QByteArray> BoardModel::roleNames() const {
    return {
        {ValueRole,    "value"},
        {FixedRole,    "fixed"},
        {NotesRole,    "notes"},
        {ConflictRole, "conflict"}
    };
}