import QtQuick

// The board, the number pad and the keyboard.
Item {
    id: screen

    required property QtObject controller
    required property var difficulties

    signal menuRequested()

    function formatTime(total) {
        const twoDigits = number => String(number).padStart(2, "0")

        const hours = Math.floor(total / 3600)
        const minutes = Math.floor(total / 60) % 60
        const time = twoDigits(minutes) + ":" + twoDigits(total % 60)

        return hours > 0 ? hours + ":" + time : time
    }

    // The visible screen receives the keyboard.
    onVisibleChanged: if (visible) forceActiveFocus()

    Keys.onPressed: event => {
        const controller = screen.controller

        // Accepted unless no case matches.
        event.accepted = true

        if (event.matches(StandardKey.Undo)) {
            controller.undo()
        } else if (event.key >= Qt.Key_1
                   && event.key <= Qt.Key_9) {
            controller.enterDigit(event.key - Qt.Key_0)
        } else {
            switch (event.key) {
            case Qt.Key_Up:    controller.moveSelection(-1, 0); break
            case Qt.Key_Down:  controller.moveSelection(1, 0); break
            case Qt.Key_Left:  controller.moveSelection(0, -1); break
            case Qt.Key_Right: controller.moveSelection(0, 1); break

            case Qt.Key_Delete:
            case Qt.Key_Backspace:
                controller.erase()
                break

            case Qt.Key_N:
                controller.notesMode = !controller.notesMode
                break

            default:
                event.accepted = false
            }
        }
    }

    AppButton {
        id: menuButton

        anchors.left: parent.left
        width: 110
        implicitHeight: 40
        text: "← Menú"
        onClicked: screen.menuRequested()
    }

    Text {
        id: header

        anchors.verticalCenter: menuButton.verticalCenter
        anchors.left: menuButton.right
        anchors.leftMargin: 32
        text: screen.formatTime(screen.controller.elapsedSeconds)
              + "   |   "
              + (screen.controller.finished
                 ? "¡Sudoku resuelto!"
                 : "Dificultad: "
                   + (screen.difficulties[
                          screen.controller.difficulty] ?? ""))
        font.pixelSize: 20
        font.bold: true
        color: Theme.text
    }

    Board {
        id: board

        anchors.top: menuButton.bottom
        anchors.topMargin: 20
        anchors.left: parent.left
        width: Math.min(parent.width - panel.width - 40,
                        parent.height - menuButton.height - 24)
        controller: screen.controller
    }

    Column {
        id: panel

        anchors.left: board.right
        anchors.leftMargin: 40
        anchors.top: board.top
        width: 260
        spacing: 12
        enabled: screen.controller.playing

        Grid {
            columns: 3
            spacing: 10

            Repeater {
                model: 9

                AppButton {
                    required property int index

                    width: 80
                    height: 64
                    text: index + 1
                    textSize: 28
                    onClicked: screen.controller.enterDigit(index + 1)
                }
            }
        }

        AppButton {
            width: parent.width
            text: screen.controller.notesMode
                  ? "Modo notas: sí" : "Modo notas: no"
            highlighted: screen.controller.notesMode
            onClicked: screen.controller.notesMode =
                           !screen.controller.notesMode
        }

        AppButton {
            width: parent.width
            text: "Borrar"
            onClicked: screen.controller.erase()
        }

        AppButton {
            width: parent.width
            text: "Deshacer"
            enabled: screen.controller.canUndo
            onClicked: screen.controller.undo()
        }
    }
}