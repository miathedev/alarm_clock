// BrightnessSettingsPage.qml: schedule and manual level.
import QtQuick

// Page of WidgetSettings. `host` is the WidgetSettings overlay (settings access,
// on-screen keyboard, widget instances).
SettingsPage {
    topMargin: Theme.s8
    required property var host
    readonly property bool auto: appSettings.brightnessAuto
    readonly property real level: appSettings.brightnessLevel
    readonly property real dayLevel: appSettings.brightnessDayLevel
    readonly property real nightLevel: appSettings.brightnessNightLevel
    readonly property int nightStart: appSettings.brightnessNightStart
    readonly property int nightEnd: appSettings.brightnessNightEnd
    readonly property bool nightOff: appSettings.brightnessNightOff
    // Step a time of day by `delta` minutes (wraps around midnight).
    function stepped(current, delta) {
        return (current + delta + 1440) % 1440
    }

    SettingsRow {
        objectName: "brightnessAutoRow"
        width: parent.width
        title: qsTr("Automatic")
        subtitle: qsTr("%1 % by day, %2 % from %3 to %4")
                  .arg(Format.levelToPercent(dayLevel)).arg(Format.levelToPercent(nightLevel))
                  .arg(Format.hhmm(nightStart)).arg(Format.hhmm(nightEnd))
        onClicked: appSettings.brightnessAuto = !auto
        ToggleSwitch { on: auto }
    }

    SectionLabel { text: qsTr("Day") }
    SliderCard {
        objectName: "brightnessDaySlider"
        width: parent.width
        title: qsTr("Day brightness")
        valueText: Format.levelToPercent(dayLevel) + " %"
        value: dayLevel
        dimmed: !auto
        onMoved: function (v) { appSettings.brightnessDayLevel = v }
    }
    SectionLabel { text: qsTr("Night") }
    SliderCard {
        objectName: "brightnessNightSlider"
        width: parent.width
        title: qsTr("Night brightness")
        valueText: Format.levelToPercent(nightLevel) + " %"
        value: nightLevel
        dimmed: !auto
        onMoved: function (v) { appSettings.brightnessNightLevel = v }
    }
    TimeRow {
        objectName: "brightnessNightStart"
        width: parent.width
        title: qsTr("Dim from")
        minutes: nightStart
        dimmed: !auto
        onStepped: function (d) { appSettings.brightnessNightStart = stepped(nightStart, d) }
    }
    TimeRow {
        objectName: "brightnessNightEnd"
        width: parent.width
        title: qsTr("Bright again at")
        minutes: nightEnd
        dimmed: !auto
        onStepped: function (d) { appSettings.brightnessNightEnd = stepped(nightEnd, d) }
    }
    SettingsRow {
        objectName: "brightnessNightOffRow"
        width: parent.width
        title: qsTr("Screen off at night")
        subtitle: qsTr("Backlight fully off; a touch wakes it for 30 s")
        opacity: auto ? 1.0 : 0.5
        onClicked: appSettings.brightnessNightOff = !nightOff
        ToggleSwitch { on: nightOff }
    }

    SectionLabel { text: qsTr("Manual") }
    SliderCard {
        objectName: "brightnessSlider"
        width: parent.width
        title: qsTr("Brightness")
        valueText: Format.levelToPercent(level) + " %"
        value: level
        dimmed: auto
        // Touching the slider switches to manual mode.
        onMoved: function (v) {
            appSettings.brightnessAuto = false
            appSettings.brightnessLevel = v
        }
    }
    Text {
        width: parent.width
        wrapMode: Text.WordWrap
        text: qsTr("Manual brightness replaces the schedule. The screen still blanks when idle; a touch wakes it.")
        color: Theme.textMuted
        font.pixelSize: Theme.typeMeta
    }
}
