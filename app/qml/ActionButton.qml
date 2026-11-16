// ActionButton.qml: labelled button with optional glyph (neutral, lit or primary).
import QtQuick

// neutral: raised on touch. lit: accent fill (for a selected option).
// primary: accent fill, bold body text, darkens while pressed (Save / Add).
Rectangle {
    id: btn
    property string text: ""
    property string glyph: ""
    property int glyphSize: 20
    property int textSize: Theme.typeMeta
    property bool lit: false
    property bool primary: false
    signal clicked()

    readonly property bool accented: lit || primary
    readonly property color ink: accented ? Theme.accentInk : Theme.textPrimary

    radius: Theme.radiusControl
    color: accented ? (ma.pressed && primary ? Qt.darker(Theme.accent, 1.2) : Theme.accent)
                    : (ma.pressed ? Theme.surfaceRaised : Theme.bgPage)
    border.color: accented ? Theme.accent : Theme.hairline
    border.width: 1

    Row {
        anchors.centerIn: parent
        spacing: btn.primary ? Theme.s12 : Theme.s8
        Icon {
            visible: btn.glyph !== ""
            glyph: btn.glyph
            color: btn.ink
            font.pixelSize: btn.glyphSize
            width: btn.glyphSize
            height: btn.glyphSize
            anchors.verticalCenter: parent.verticalCenter
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: btn.text
            color: btn.ink
            font.pixelSize: btn.textSize
            font.bold: btn.primary
        }
    }
    MouseArea {
        id: ma
        anchors.fill: parent
        onClicked: btn.clicked()
    }
}
