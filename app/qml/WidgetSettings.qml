// WidgetSettings.qml: Settings page of one widget.
import QtQuick

// Settings page of ONE start-page widget (opened by the gear button in the
// WidgetPicker). Values live in appSettings (typed view on layoutService,
// persisted in layout.json), the widgets react to widgetSettingChanged.
//
//   clock    show date
//   weather  location name
//   radio    station list (remove) + station search (radio-browser.info) to add
//   rain     sound file (from the device) + duration
//   rss      feed (presets or custom URL)
//   volume   alarm volume (with preview) + radio volume
//   brightness  automatic (time of day) or manual panel brightness
//
// Full-screen overlay with one shared on-screen keyboard for the text fields
// (EGLFS has no input method).
Rectangle {
    id: root
    objectName: "widgetSettings"
    color: Theme.bgPage
    visible: false


    property string widgetName: ""
    /// RadioWidget instance (owns the station list + its persistence).
    property var radioWidget: null
    /// RainWidget instance (selected sound + duration + running state).
    property var rainWidget: null
    /// Text field the keyboard currently types into.
    property var activeField: null

    readonly property var titles: ({
        clock: qsTr("Clock"), weather: qsTr("Weather"),
        radio: qsTr("Internet radio"), rain: qsTr("Rain sound"), rss: qsTr("RSS feed"),
        volume: qsTr("Volume"), brightness: qsTr("Brightness")
    })
    readonly property var rssPresets: [
        { name: "Tagesschau", url: "https://www.tagesschau.de/index~rss2.xml" },
        { name: "heise online", url: "https://www.heise.de/rss/heise-atom.xml" },
        { name: "BBC World", url: "https://feeds.bbci.co.uk/news/world/rss.xml" },
        { name: "Hacker News", url: "https://hnrss.org/frontpage" }
    ]

    function open(name) {
        widgetName = name
        activeField = null
        osk.close()
        visible = true
    }
    function close() {
        stopPreview()
        if (activeField)
            activeField.submitted(activeField.text) // don't lose typed text
        activeField = null
        osk.close()
        visible = false
    }
    // Alarm preview: plays the default alarm sound at the current alarm volume.
    // Only stops what IT started - never a really ringing alarm.
    property bool previewing: false
    function startPreview() {
        previewing = true
        soundService.play("qrc:/sounds/alarm.wav")
    }
    function stopPreview() {
        if (previewing)
            soundService.stop()
        previewing = false
    }
    Connections {
        target: soundService
        function onPlayingChanged() { if (!soundService.playing) root.previewing = false }
    }
    function openKeyboard(field) {
        activeField = field
        osk.open()
    }

    MouseArea { anchors.fill: parent } // swallow touches

    //--- header ---------------------------------------------------------------
    Item {
        id: header
        width: parent.width
        height: Theme.headerHeight
        Text {
            x: Theme.pageMargin + Theme.s8
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("%1 settings").arg(root.titles[root.widgetName] || "")
            color: Theme.textPrimary
            font.pixelSize: Theme.typeTitle
        }
        IconButton {
            objectName: "widgetSettingsClose"
            anchors.right: parent.right
            anchors.rightMargin: Theme.pageMargin
            anchors.verticalCenter: parent.verticalCenter
            glyph: Theme.iXmark
            onClicked: root.close()
        }
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.hairline }
    }

    Loader {
        id: page
        anchors.top: header.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: osk.visible ? osk.top : parent.bottom
        active: root.visible
        sourceComponent: {
            switch (root.widgetName) {
            case "clock": return clockPage
            case "weather": return weatherPage
            case "radio": return radioPage
            case "rain": return rainPage
            case "rss": return rssPage
            case "volume": return volumePage
            case "brightness": return brightnessPage
            default: return null
            }
        }
    }

    OnScreenKeyboard {
        id: osk
        objectName: "settingsKeyboard"
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        visible: false
        z: 5
        onKeyPressed: function (text) {
            if (root.activeField)
                root.activeField.input.insert(root.activeField.input.cursorPosition, text)
        }
        onBackspacePressed: {
            const f = root.activeField
            if (f && f.input.cursorPosition > 0)
                f.input.remove(f.input.cursorPosition - 1, f.input.cursorPosition)
        }
        onReturnPressed: {
            const f = root.activeField
            osk.close()
            if (f)
                f.submitted(f.text)
        }
    }

    //--- pages ----------------------------------------------------------------
    Component {
        id: clockPage
        ClockSettingsPage { host: root }
    }
    Component {
        id: weatherPage
        WeatherSettingsPage { host: root }
    }
    Component {
        id: radioPage
        RadioSettingsPage { host: root }
    }
    Component {
        id: rssPage
        RssSettingsPage { host: root }
    }
    Component {
        id: volumePage
        VolumeSettingsPage { host: root }
    }
    Component {
        id: brightnessPage
        BrightnessSettingsPage { host: root }
    }
    Component {
        id: rainPage
        RainSettingsPage { host: root }
    }
}
