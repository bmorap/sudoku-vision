import QtQuick

// A white card over a darker screen. Its children go in a column.
Rectangle {
    id: shade

    default property alias content: column.data

    color: Theme.shade

    // Clicks must not reach what is behind.
    MouseArea {
        anchors.fill: parent
    }

    Rectangle {
        anchors.centerIn: parent
        width: 420
        height: column.height + 48
        radius: 14
        color: Theme.background

        Column {
            id: column

            x: 24
            y: 24
            width: parent.width - 48
            spacing: 16
        }
    }
}