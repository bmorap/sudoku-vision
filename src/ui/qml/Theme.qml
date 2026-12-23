pragma Singleton

import QtQuick

// All the colors of the interface. The dark theme will only change this file.
QtObject {
    readonly property color background: "#ffffff"
    readonly property color text: "#0b1b33"
    readonly property color mutedText: "#5b6472"
    readonly property color accent: "#2f76d9"
    readonly property color shade: "#800b1b33"  // Half transparent

    readonly property color boardLine: "#0b1b33"
    readonly property color cellLine: "#c9ced6"

    readonly property color cellRelated: "#e6effb"
    readonly property color cellSame: "#bcd5f8"
    readonly property color cellConflict: "#fddcdc"
    readonly property color conflictText: "#d92020"

    readonly property color button: "#f7f9fc"
    readonly property color buttonPressed: "#e1e9f5"
    readonly property color buttonBorder: "#b9c8df"
}