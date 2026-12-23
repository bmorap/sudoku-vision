import QtQuick

Rectangle {
    id: button

    property alias text: label.text
    property alias textSize: label.font.pixelSize
    property bool highlighted: false

    signal clicked()

    implicitHeight: 52
    radius: 10
    opacity: enabled ? 1 : 0.4

    color: highlighted ? Theme.accent
         : mouse.pressed ? Theme.buttonPressed
         : Theme.button

    border.color: highlighted ? Theme.accent : Theme.buttonBorder

    Text {
        id: label
        anchors.centerIn: parent
        font.pixelSize: 18
        font.bold: true
        color: button.highlighted ? Theme.background : Theme.text
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        onClicked: button.clicked()
    }
}