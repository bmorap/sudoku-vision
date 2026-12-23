import QtQuick

// Covers the screen and asks before doing something permanent.
Rectangle {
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
    color: Theme.shade

    Keys.onEscapePressed: visible = false

    // Clicks must not reach the buttons behind.
    MouseArea {
        anchors.fill: parent
    }

    Rectangle {
        anchors.centerIn: parent
        width: 420
        height: content.height + 48
        radius: 14
        color: Theme.background

        Column {
            id: content

            x: 24
            y: 24
            width: parent.width - 48
            spacing: 16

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
    }
}