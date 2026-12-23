import QtQuick

// One cell of the board: a digit, or up to nine notes.
Rectangle {
    id: cell

    // Filled by BoardModel
    required property int index
    required property int value
    required property bool fixed
    required property int notes
    required property bool conflict

    // Filled by Board
    property bool selected: false
    property bool related: false
    property bool same: false

    signal clicked()

    border.color: Theme.cellLine
    border.width: 1

    color: conflict ? Theme.cellConflict
         : same ? Theme.cellSame
         : related || selected ? Theme.cellRelated
         : Theme.background

    Text {
        anchors.centerIn: parent
        visible: cell.value !== 0
        text: cell.value
        font.pixelSize: cell.height * 0.55
        font.bold: cell.fixed
        color: cell.conflict ? Theme.conflictText
             : cell.fixed ? Theme.text
             : Theme.accent
    }

    // Created only if there are notes. Each digit has a fixed place.
    Loader {
        anchors.fill: parent
        anchors.margins: 4
        active: cell.notes !== 0

        sourceComponent: Grid {
            id: grid
            columns: 3

            Repeater {
                model: 9

                Text {
                    required property int index

                    width: grid.width / 3
                    height: grid.height / 3
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter

                    // Bit 0 is digit 1.
                    text: cell.notes & (1 << index) ? index + 1 : ""
                    font.pixelSize: cell.height * 0.22
                    color: Theme.mutedText
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: cell.selected
        color: "transparent"
        border.color: Theme.accent
        border.width: 3
    }

    MouseArea {
        anchors.fill: parent
        onClicked: cell.clicked()
    }
}