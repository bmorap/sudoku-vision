import QtQuick

// The 81 cells, the highlighting and the thick lines.
Item {
    id: board

    required property QtObject controller

    // Whole pixels, so every cell has the same size.
    readonly property int cellSize: Math.floor(width / 9)

    readonly property int selected: controller.selected
    readonly property int selectedRow: Math.floor(selected / 9)
    readonly property int selectedColumn: selected % 9

    // 0 if there is no selection or the cell is empty.
    readonly property int selectedValue:
        selected >= 0 && cells.count === 81
            ? cells.itemAt(selected).value : 0

    function isRelated(row, column) {
        if (selected < 0) {
            return false
        }

        return row === selectedRow
            || column === selectedColumn
            || (Math.floor(row / 3) === Math.floor(selectedRow / 3)
                && Math.floor(column / 3)
                   === Math.floor(selectedColumn / 3))
    }

    height: width

    Repeater {
        id: cells

        model: board.controller.board

        Cell {
            readonly property int row: Math.floor(index / 9)
            readonly property int column: index % 9

            x: column * board.cellSize
            y: row * board.cellSize
            width: board.cellSize
            height: board.cellSize

            selected: index === board.selected
            related: board.isRelated(row, column)
            same: value !== 0 && value === board.selectedValue

            onClicked: board.controller.selected = index
        }
    }

    // Thick lines every three cells: 4 vertical and 4 horizontal.
    Repeater {
        model: 4

        Item {
            id: line

            required property int index
            readonly property int position:
                index * 3 * board.cellSize - 1

            Rectangle {
                x: line.position
                y: -1
                width: 3
                height: 9 * board.cellSize + 3
                color: Theme.boardLine
            }

            Rectangle {
                x: -1
                y: line.position
                width: 9 * board.cellSize + 3
                height: 3
                color: Theme.boardLine
            }
        }
    }
}