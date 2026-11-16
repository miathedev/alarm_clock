// WeatherSettingsPage.qml: place name and demo mode.
import QtQuick

// Page of WidgetSettings. `host` is the WidgetSettings overlay (settings access,
// on-screen keyboard, widget instances).
SettingsPage {
    topMargin: Theme.s8
    required property var host

    SectionLabel { text: qsTr("Location name") }
    SettingsTextField {
        objectName: "weatherLocationField"
        autoSubmit: true
        width: parent.width
        placeholder: qsTr("Home")
        text: appSettings.weatherLocation
        onActivated: function (f) { host.openKeyboard(f) }
        onSubmitted: function (t) {
            appSettings.weatherLocation = t.trim()
        }
    }
    // Feedback: what the card currently shows (updates on save).
    Row {
        spacing: Theme.s8
        height: Theme.touchMin / 2
        Icon {
            glyph: Theme.iCheck
            color: Theme.positive
            font.pixelSize: Theme.iconSize
            width: Theme.iconSize; height: parent.height
        }
        Text {
            objectName: "weatherLocationShown"
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            text: qsTr("Shown on the card: %1").arg(
                      appSettings.weatherLocation !== ""
                      ? appSettings.weatherLocation : qsTr("Home (default)"))
            color: Theme.textSecondary
            font.pixelSize: Theme.typeMeta
        }
    }
    SectionLabel { text: qsTr("Demo") }
    SettingsRow {
        width: parent.width
        title: qsTr("Demo mode")
        subtitle: qsTr("DEMO badge, tap cycles conditions")
        onClicked: appSettings.weatherDemo = !appSettings.weatherDemo
        ToggleSwitch { on: appSettings.weatherDemo }
    }
    Text {
        width: parent.width
        wrapMode: Text.WordWrap
        text: qsTr("Live weather from Open-Meteo.com for this place. Demo mode shows fake values instead.")
        color: Theme.textMuted
        font.pixelSize: Theme.typeMeta
    }
}
