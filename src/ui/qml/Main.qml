import QtQuick

Window {
    id: window

    // Received from main.cpp
    required property QtObject controller

    readonly property var difficulties:
        ["Fácil", "Medio", "Difícil", "Experto"]

    function formatTime(total) {
        const twoDigits = number => String(number).padStart(2, "0")

        const hours = Math.floor(total / 3600)
        const minutes = Math.floor(total / 60) % 60
        const time = twoDigits(minutes) + ":" + twoDigits(total % 60)

        return hours > 0 ? hours + ":" + time : time
    }

    width: 960
    height: 640
    minimumWidth: 760
    minimumHeight: 520
    visible: true
    title: "Sudoku Vision"
    color: Theme.background

    Item {
        id: content

        anchors.fill: parent
        anchors.margins: 24
        focus: true

        Keys.onPressed: event => {
            const controller = window.controller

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

        Text {
            id: header

            anchors.horizontalCenter: board.horizontalCenter
            text: window.formatTime(window.controller.elapsedSeconds)
                  + "   |   "
                  + (window.controller.finished
                     ? "¡Sudoku resuelto!"
                     : "Dificultad: "
                       + (window.difficulties[
                              window.controller.difficulty] ?? ""))
            font.pixelSize: 20
            font.bold: true
            color: Theme.text
        }

        Board {
            id: board

            anchors.top: header.bottom
            anchors.topMargin: 20
            anchors.left: parent.left
            width: Math.min(parent.width - panel.width - 40,
                            parent.height - header.height - 24)
            controller: window.controller
        }

        Column {
            id: panel

            anchors.left: board.right
            anchors.leftMargin: 40
            anchors.top: board.top
            width: 260
            spacing: 12
            enabled: window.controller.playing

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
                        onClicked: window.controller.enterDigit(index + 1)
                    }
                }
            }

            AppButton {
                width: parent.width
                text: window.controller.notesMode
                      ? "Modo notas: sí" : "Modo notas: no"
                highlighted: window.controller.notesMode
                onClicked: window.controller.notesMode =
                               !window.controller.notesMode
            }

            AppButton {
                width: parent.width
                text: "Borrar"
                onClicked: window.controller.erase()
            }

            AppButton {
                width: parent.width
                text: "Deshacer"
                enabled: window.controller.canUndo
                onClicked: window.controller.undo()
            }
        }
    }
}