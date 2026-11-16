// VolumeSettingsPage.qml: alarm, radio and rain level.
import QtQuick

// Page of WidgetSettings. `host` is the WidgetSettings overlay (settings access,
// on-screen keyboard, widget instances).
SettingsPage {
    id: page
    required property var host

    SectionLabel { text: qsTr("Alarm") }
    SliderCard {
        width: parent.width
        value: appSettings.volumeAlarm
        valueText: Math.round(value * 100) + " %"
        onMoved: function (v) { appSettings.volumeAlarm = v }
        title: qsTr("Alarm volume")
        valueName: "alarmVolumeValue"
        sliderName: "alarmVolumeSlider"
        // Preview: plays the default alarm sound looped, tap again to stop.
        IconButton {
            objectName: "alarmVolumePreview"
            glyph: page.host.previewing ? Theme.iStop : Theme.iPlay
            glyphColor: Theme.accent
            onClicked: page.host.previewing ? page.host.stopPreview() : page.host.startPreview()
        }
    }

    SectionLabel { text: qsTr("Internet radio") }
    SliderCard {
        width: parent.width
        value: appSettings.volumeRadio
        valueText: Math.round(value * 100) + " %"
        onMoved: function (v) { appSettings.volumeRadio = v }
        title: qsTr("Radio volume")
        valueName: "radioVolumeValue"
        sliderName: "radioVolumeSlider"
    }

    SectionLabel { text: qsTr("Rain sound") }
    SliderCard {
        width: parent.width
        value: appSettings.volumeRain
        valueText: Math.round(value * 100) + " %"
        onMoved: function (v) { appSettings.volumeRain = v }
        title: qsTr("Rain volume")
        valueName: "rainVolumeValue"
        sliderName: "rainVolumeSlider"
    }

    Text {
        width: parent.width
        wrapMode: Text.WordWrap
        text: qsTr("Changes apply immediately. If radio or rain is playing you hear the new level right away.")
        color: Theme.textMuted
        font.pixelSize: Theme.typeMeta
    }
}
