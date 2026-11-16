// RainSettingsPage.qml: rain sound file and timer duration.
import QtQuick

// Page of WidgetSettings. `host` is the WidgetSettings overlay, its rainWidget
// owns the sound list and the selection.
SettingsPage {
    id: page
    required property var host
    readonly property var rain: host.rainWidget
    readonly property var durations: [15, 30, 60, 120]

    SectionLabel { text: qsTr("Sound") }
    Repeater {
        objectName: "rainSoundRepeater"
        model: page.rain ? page.rain.sounds : []
        delegate: SettingsRow {
            required property var modelData
            required property int index
            width: parent.width
            title: modelData.name
            highlighted: page.rain && index === page.rain.soundIndex
            onClicked: page.rain.selectSound(modelData.file)
            Icon {
                visible: page.rain && index === page.rain.soundIndex
                anchors.verticalCenter: parent.verticalCenter
                glyph: Theme.iCheck
                color: Theme.accent
                font.pixelSize: Theme.iconSize
                width: Theme.touchMin
                height: Theme.iconSize
            }
        }
    }
    Text {
        width: parent.width
        visible: !page.rain || page.rain.sounds.length === 0
        wrapMode: Text.WordWrap
        text: qsTr("No rain sounds found")
        color: Theme.textMuted
        font.pixelSize: Theme.typeMeta
    }

    SectionLabel { text: qsTr("Stops after") }
    Row {
        spacing: Theme.s8
        Repeater {
            model: page.durations
            delegate: Chip {
                required property int modelData
                objectName: "rainMinutes-" + modelData
                width: (page.width - 2 * Theme.pageMargin - 3 * Theme.s8) / 4
                height: Theme.touchMin
                text: qsTr("%1 min").arg(modelData)
                fontSize: Theme.typeMeta
                on: page.rain && page.rain.minutes === modelData
                onClicked: appSettings.rainMinutes = modelData
            }
        }
    }
}
