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
    opacity: alarm.enabled ? 1.0 : 0.5

    Row {
        anchors.fill: parent
        anchors.margins: Theme.s16
        spacing: Theme.s12

        Column {
            width: 110
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.s4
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
            width: 86
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.s4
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

        // Row actions: arm/disarm, edit, delete (56 px hit area each).
        Row {
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.s8
            IconButton {
                size: 56
                glyph: row.alarm.enabled ? Theme.iCheck : Theme.iXmark
                glyphColor: row.alarm.enabled ? Theme.positive : Theme.textMuted
                onClicked: row.toggleRequested()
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
