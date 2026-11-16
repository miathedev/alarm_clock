// SleepWidget.qml: Button that turns the screen off.
import QtQuick

// Sleep card: one big button that turns the screen off right away
// (BacklightService.sleepNow -> backlight 0). Radio / rain keep playing, the
// next touch wakes the screen (that first touch is swallowed, see
// wakeCatcher in Main.qml) and a ringing alarm wakes it too.
Card {
    id: root
    objectName: "sleepWidget"


    implicitHeight: 144

    Column {
        anchors.fill: parent
        anchors.margins: Theme.s24
        spacing: Theme.s8

        Rectangle {
            id: button
            objectName: "sleepButton"
            width: parent.width
            height: 80
            radius: Theme.radiusControl
            color: ma.pressed ? Theme.surfaceRaised : Theme.bgPage
            border.color: Theme.hairline
            border.width: 1

            Row {
                anchors.centerIn: parent
                spacing: Theme.s12
                Icon {
                    glyph: Theme.iMoon
                    color: Theme.accent
                    font.pixelSize: Theme.iconSizeLg
                    width: Theme.iconSizeLg
                    height: Theme.iconSizeLg
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Sleep mode")
                    color: Theme.textPrimary
                    font.pixelSize: Theme.typeBody
                }
            }
            MouseArea {
                id: ma
                anchors.fill: parent
                onClicked: backlight.sleepNow()
            }
        }
        Text {
            width: parent.width
            text: qsTr("Screen off, sound keeps playing. Touch wakes it.")
            color: Theme.textMuted
            font.pixelSize: Theme.typeMeta
            elide: Text.ElideRight
        }
    }
}
