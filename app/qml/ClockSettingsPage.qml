// ClockSettingsPage.qml: show date.
import QtQuick

// Page of WidgetSettings. `host` is the WidgetSettings overlay (settings access,
// on-screen keyboard, widget instances).
SettingsPage {
    topMargin: Theme.s16
    required property var host

    SettingsRow {
        width: parent.width
        title: qsTr("Show date")
        onClicked: appSettings.clockShowDate = !appSettings.clockShowDate
        ToggleSwitch { on: appSettings.clockShowDate }
    }
}
