import QtQuick

// Asks before doing something permanent.
Card {
    id: dialog

    property alias title: titleText.text
    property alias message: messageText.text
    property alias acceptText: acceptButton.text

    signal accepted()

    function open() {
        visible = true
        forceActiveFocus()
    }

    visible: false

    Keys.onEscapePressed: visible = false

    Text {
        id: titleText
        width: parent.width
        wrapMode: Text.WordWrap
        font.pixelSize: 22
        font.bold: true
        color: Theme.text
    }

    Text {
        id: messageText
        width: parent.width
        wrapMode: Text.WordWrap
        font.pixelSize: 16
        color: Theme.mutedText
    }

    Row {
        spacing: 12

        AppButton {
            width: 180
            text: "Cancelar"
            onClicked: dialog.visible = false
        }

        AppButton {
            id: acceptButton
            width: 180
            highlighted: true

            onClicked: {
                dialog.visible = false
                dialog.accepted()
            }
        }
    }
}