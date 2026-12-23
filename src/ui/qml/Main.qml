import QtQuick
import QtQuick.Effects

// The window. It decides which screen is visible.
Window {
    id: window

    // Received from main.cpp
    required property QtObject controller

    property bool inGame: false

    readonly property var difficulties:
        ["Fácil", "Medio", "Difícil", "Experto"]

    function showMenu() {
        controller.returnToMenu()
        inGame = false
    }

    // Another game with the same difficulty.
    function playAgain() {
        menu.difficulty = controller.difficulty
        menu.startNewGame()

        // The menu shows the error.
        if (menu.failed) {
            showMenu()
        }
    }

    width: 960
    height: 640
    minimumWidth: 760
    minimumHeight: 520
    visible: true
    title: "Sudoku Vision"
    color: Theme.background

    MenuScreen {
        id: menu

        anchors.fill: parent
        visible: !window.inGame
        controller: window.controller
        difficulties: window.difficulties
        onGameStarted: window.inGame = true
    }

    GameScreen {
        id: game

        anchors.fill: parent
        anchors.margins: 24
        visible: window.inGame
        controller: window.controller
        difficulties: window.difficulties
        onMenuRequested: window.showMenu()

        // Blurred only while there is a card in front.
        layer.enabled: victory.visible
        layer.effect: MultiEffect {
            blurEnabled: true
            blur: 1
            blurMax: 32
        }
    }

    VictoryCard {
        id: victory

        anchors.fill: parent
        visible: window.inGame && window.controller.finished
        time: game.time
        difficultyName:
            window.difficulties[window.controller.difficulty] ?? ""
        difficultyCompleted: window.controller.difficultyCompleted
        onNewGameRequested: window.playAgain()
        onMenuRequested: window.showMenu()
    }
}