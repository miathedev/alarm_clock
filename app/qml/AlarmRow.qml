// AlarmRow.qml: one alarm in the list (time, weekdays, label, actions).
import QtQuick

// Shows an alarm (LOCAL time - alarms are stored in UTC) and reports the three
// row actions as signals, the owner decides what they do.
Rectangle {
    id: row
    // Role of alarmListModel (the Alarm gadget).
    required property var alarm
    signal toggleRequested()
    signal editRequested()
    signal removeRequested()

    height: Theme.rowHeight
    radius: Theme.radiusControl
    color: Theme.surface
    border.color: Theme.hairline
    border.width: 1

    Row {
        anchors.fill: parent
        anchors.margins: Theme.s16
        spacing: Theme.s12

        Column {
            width: 110
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.s4
            opacity: row.alarm.enabled ? 1.0 : 0.4 // dimmed while disarmed
            Text {
                width: parent.width
                height: 40
                text: Qt.formatTime(timeZone.toLocalTimeOfDays(row.alarm.weekdaysUtc,
                                                               row.alarm.timeUtc), "HH:mm")
                color: Theme.textPrimary
                font.pixelSize: Theme.typeTime
                font.bold: true
            }
            // Week strip: the selected weekdays are lit (M T W T F S S).
            Row {
                id: weekStrip
                height: 24
                readonly property int days: timeZone.toLocalDays(row.alarm.weekdaysUtc,
                                                                 row.alarm.timeUtc)
                Repeater {
                    model: timeZone.getWeekdayNames()
                    Text {
                        required property string modelData
                        required property int index
                        readonly property bool on: (weekStrip.days >> index) & 1
                        width: 15
                        height: 24
                        horizontalAlignment: Text.AlignHCenter
                        text: modelData.charAt(0)
                        color: on ? Theme.accent : Theme.textMuted
                        font.pixelSize: Theme.typeMeta
                        font.bold: on
                    }
                }
            }
        }

        // Label + sound indicator.
        Column {
            width: 78
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.s4
            opacity: row.alarm.enabled ? 1.0 : 0.4
            Text {
                width: parent.width
                height: 32
                text: row.alarm.label.length > 0 ? row.alarm.label : "-"
                color: Theme.textSecondary
                font.pixelSize: Theme.typeBody
                elide: Text.ElideRight
            }
            Icon {
                glyph: row.alarm.soundSource.length > 0 ? Theme.iVolumeHigh : Theme.iBellSlash
                color: Theme.textMuted
                font.pixelSize: 20
                width: 20
                height: 20
            }
        }

        // Row actions: arm/disarm switch, edit, delete (56 px hit area each).
        Row {
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.s8
            // Arm switch with a text state ("On"/"Off"), so a disarmed alarm
            // is never mistaken for a status icon.
            Item {
                objectName: "alarmArmSwitch"
                width: 64
                height: 56
                Column {
                    anchors.centerIn: parent
                    spacing: Theme.s4
                    ToggleSwitch {
                        anchors.horizontalCenter: parent.horizontalCenter
                        on: row.alarm.enabled
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: row.alarm.enabled ? qsTr("On") : qsTr("Off")
                        color: row.alarm.enabled ? Theme.accent : Theme.textMuted
                        font.pixelSize: Theme.typeMeta
                        font.bold: true
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: row.toggleRequested()
                }
            }
            IconButton {
                size: 56
                glyph: Theme.iPen
                glyphColor: Theme.textSecondary
                onClicked: row.editRequested()
            }
            IconButton {
                size: 56
                glyph: Theme.iTrash
                glyphColor: Theme.negative
                onClicked: row.removeRequested()
            }
        }
    }
}
