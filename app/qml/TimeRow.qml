// TimeRow.qml: time of day row with minus/plus buttons.
import QtQuick

// Time of day with -/+ buttons (15 min steps, wraps around midnight).
SettingsRow {
    id: tr
    property int minutes: 0
    property bool dimmed: false
    signal stepped(int delta)
    opacity: dimmed ? 0.5 : 1.0
    Row {
        spacing: 0
        IconButton { glyph: Theme.iMinus; onClicked: tr.stepped(-15) }
        Text {
            width: 96; height: Theme.touchMin
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: Format.hhmm(tr.minutes)
            color: Theme.textPrimary
            font.pixelSize: Theme.typeBody
        }
        IconButton { glyph: Theme.iPlus; onClicked: tr.stepped(15) }
    }
}
