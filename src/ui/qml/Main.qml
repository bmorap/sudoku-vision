import QtQuick

// The window. It decides which screen is visible.
Window {
    id: window

    // Received from main.cpp
    required property QtObject controller

    property bool inGame: false

    readonly property var difficulties:
        ["Fácil", "Medio", "Difícil", "Experto"]

    width: 960
    height: 640
    minimumWidth: 760
    minimumHeight: 520
    visible: true
    title: "Sudoku Vision"
    color: Theme.background

    MenuScreen {
        anchors.fill: parent
        visible: !window.inGame
        controller: window.controller
        difficulties: window.difficulties
        onGameStarted: window.inGame = true
    }

    GameScreen {
        anchors.fill: parent
        anchors.margins: 24
        visible: window.inGame
        controller: window.controller
        difficulties: window.difficulties

        onMenuRequested: {
            window.controller.returnToMenu()
            window.inGame = false
        }
    }
}