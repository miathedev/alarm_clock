// Chip.qml: toggle chip (weekday letters, presets) lit with the accent while on.
import QtQuick

// Selectable pill. The owner sets `on` (a binding) and reacts to `clicked`.
Rectangle {
    id: chip
    property string text: ""
    property bool on: false
    property bool bold: false
    property int fontSize: Theme.typeBody
    property color offColor: Theme.surfaceRaised
    signal clicked()

    radius: Theme.radiusControl
    color: on ? Theme.accent : offColor
    border.color: on ? Theme.accent : Theme.textMuted
    border.width: 1

    Text {
        anchors.centerIn: parent
        text: chip.text
        color: chip.on ? Theme.accentInk : Theme.textSecondary
        font.pixelSize: chip.fontSize
        font.bold: chip.bold && chip.on
    }
    MouseArea {
        anchors.fill: parent
        onClicked: chip.clicked()
    }
}
