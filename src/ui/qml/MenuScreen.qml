import QtQuick

// Continue a game, or start one with the chosen difficulty.
Item {
    id: screen

    required property QtObject controller
    required property var difficulties

    property int difficulty: 1
    property bool failed: false

    signal gameStarted()

    function continueGame() {
        failed = false
        controller.resume()
        gameStarted()
    }

    function startNewGame() {
        failed = !controller.newGame(difficulty)

        if (!failed) {
            gameStarted()
        }
    }

    Column {
        anchors.centerIn: parent
        width: 440
        spacing: 16

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            bottomPadding: 24
            text: "Sudoku"
            font.pixelSize: 72
            font.bold: true
            color: Theme.text
        }

        AppButton {
            width: parent.width
            implicitHeight: 60
            text: "Continuar partida"
            highlighted: true
            enabled: screen.controller.canContinue
            onClicked: screen.continueGame()
        }

        AppButton {
            width: parent.width
            implicitHeight: 60
            text: "Partida nueva"

            // A paused game would be lost: ask first.
            onClicked: screen.controller.canContinue
                       ? confirmation.open()
                       : screen.startNewGame()
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            topPadding: 16
            text: "Dificultad:"
            font.pixelSize: 18
            color: Theme.mutedText
        }

        Row {
            spacing: 8

            Repeater {
                model: screen.difficulties

                AppButton {
                    required property int index
                    required property string modelData

                    width: 104
                    implicitHeight: 44
                    text: modelData
                    textSize: 16
                    highlighted: index === screen.difficulty
                    onClicked: screen.difficulty = index
                }
            }
        }

        // Always takes up space, so nothing moves when it appears.
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "No se pudo iniciar la partida."
            opacity: screen.failed ? 1 : 0
            font.pixelSize: 16
            color: Theme.conflictText
        }
    }

    ConfirmDialog {
        id: confirmation

        anchors.fill: parent
        title: "¿Empezar otra partida?"
        message: "Perderás la partida que tienes en pausa."
        acceptText: "Empezar otra"
        onAccepted: screen.startNewGame()
    }
}