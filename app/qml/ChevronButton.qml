// ChevronButton.qml: small up/down arrow button of the time stepper.
import QtQuick

Rectangle {
    id: chev
    property string glyph: ""
    signal clicked()
    width: 72
    height: 56
    radius: Theme.radiusControl
    color: chevMa.pressed ? Theme.surfaceRaised : Theme.bgPage
    border.color: Theme.hairline
    border.width: 1
    Icon {
        anchors.centerIn: parent
        glyph: chev.glyph
        color: Theme.textPrimary
        font.pixelSize: Theme.iconSize
        width: Theme.iconSize
        height: Theme.iconSize
    }
    MouseArea {
        id: chevMa
        anchors.fill: parent
        onClicked: chev.clicked()
    }
}
