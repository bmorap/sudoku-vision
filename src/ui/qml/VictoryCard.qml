import QtQuick

// Appears over the finished board.
Card {
    id: card

    required property string time
    required property string difficultyName
    required property bool difficultyCompleted

    signal newGameRequested()
    signal menuRequested()

    Trophy {
        anchors.horizontalCenter: parent.horizontalCenter
    }

    Text {
        width: parent.width
        horizontalAlignment: Text.AlignHCenter
        text: "¡Felicidades!"
        font.pixelSize: 40
        font.bold: true
        color: Theme.text
    }

    // Only when there are no new puzzles left in this difficulty.
    Text {
        width: parent.width
        visible: card.difficultyCompleted
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        text: "Completaste toda la dificultad "
              + card.difficultyName + "."
        font.pixelSize: 18
        color: Theme.accent
    }

    Text {
        width: parent.width
        horizontalAlignment: Text.AlignHCenter
        text: "Tiempo final: " + card.time
        font.pixelSize: 20
        color: Theme.mutedText
    }

    AppButton {
        width: parent.width
        text: "Partida nueva"
        highlighted: true
        onClicked: card.newGameRequested()
    }

    AppButton {
        width: parent.width
        text: "Menú principal"
        onClicked: card.menuRequested()
    }
}