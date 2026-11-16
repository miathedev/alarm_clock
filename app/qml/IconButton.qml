// IconButton.qml: round 64 px icon button for use inside rows.
import QtQuick

// Round icon button used inside rows (own touch target, 64 px).
Rectangle {
    id: btn
    property string glyph: ""
    property color glyphColor: Theme.textPrimary
    property int size: Theme.touchMin
    signal clicked()
    width: size; height: size
    radius: Theme.radiusControl
    color: btnMa.pressed ? Theme.surfaceRaised : "transparent"
    Icon {
        anchors.centerIn: parent
        glyph: btn.glyph
        color: btn.glyphColor
        font.pixelSize: Theme.iconSize
        width: Theme.iconSize; height: Theme.iconSize
    }
    MouseArea { id: btnMa; anchors.fill: parent; onClicked: btn.clicked() }
}
