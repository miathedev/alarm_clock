// RssSettingsPage.qml: preset feeds and custom URL.
import QtQuick

// Page of WidgetSettings. `host` is the WidgetSettings overlay (settings access,
// on-screen keyboard, widget instances).
SettingsPage {
    topMargin: Theme.s8
    required property var host
    readonly property string current: appSettings.rssUrl !== "" ? appSettings.rssUrl : rssService.url.toString()

    SectionLabel { text: qsTr("Feed") }
    Repeater {
        model: host.rssPresets
        delegate: SettingsRow {
            required property var modelData
            width: parent.width
            title: modelData.name
            highlighted: modelData.url === current
            onClicked: appSettings.rssUrl = modelData.url
            Icon {
                visible: modelData.url === current
                anchors.verticalCenter: parent.verticalCenter
                glyph: Theme.iCheck
                color: Theme.accent
                font.pixelSize: Theme.iconSize
                width: Theme.touchMin; height: Theme.iconSize
            }
        }
    }
    SectionLabel { text: qsTr("Custom feed URL") }
    SettingsTextField {
        objectName: "rssUrlField"
        width: parent.width
        placeholder: "https://..."
        text: current
        onActivated: function (f) { host.openKeyboard(f) }
        onSubmitted: function (t) {
            const u = t.trim()
            if (u !== "" && u !== current)
                appSettings.rssUrl = u
        }
    }
}
