// WidgetPicker.qml: Settings menu: show or hide widgets.
import QtQuick

// Overlay to add/remove start-page widgets. One row per widget with a
// toggle, state is persisted via layoutService (FlowWidget listens to
// widgetVisibleChanged). Close = X button or tapping the dimmed background.
Rectangle {
    id: root
    color: Theme.scrim
    visible: false


    /// { name, label, glyph, defaultOn } - `name` = FlowWidget.widgetName.
    readonly property var entries: [
        { name: "clock", label: qsTr("Clock"), glyph: Theme.iClock, defaultOn: true },
        { name: "weather", label: qsTr("Weather"), glyph: Theme.iCloudSun, defaultOn: true },
        { name: "radio", label: qsTr("Internet radio"), glyph: Theme.iRadio, defaultOn: false },
        { name: "rain", label: qsTr("Rain sound"), glyph: Theme.iCloudRain, defaultOn: false },
        { name: "rss", label: qsTr("RSS feed"), glyph: Theme.iRss, defaultOn: false },
        { name: "sleep", label: qsTr("Sleep mode"), glyph: Theme.iMoon, defaultOn: false, hasSettings: false },
        // Not widgets: no switch, the row opens its settings page directly.
        { name: "volume", label: qsTr("Volume"), glyph: Theme.iVolumeHigh, toggleable: false },
        { name: "brightness", label: qsTr("Brightness"), glyph: Theme.iSun, toggleable: false }
    ]
    // Bumped on every change so the row bindings re-read layoutService.
    property int revision: 0
    function isOn(entry) { revision; return layoutService.isWidgetVisible(entry.name, entry.defaultOn) }
    /// Emitted when the gear of a row is tapped (Main.qml opens WidgetSettings).
    signal settingsRequested(string widgetName)
    function open() { visible = true }
    function close() { visible = false }

    Connections {
        target: layoutService
        function onWidgetVisibleChanged() { root.revision++ }
    }

    MouseArea { anchors.fill: parent; onClicked: root.close() }

    Card {
        anchors.centerIn: parent
        width: parent.width - 2 * Theme.pageMargin
        height: header.height + list.height + 2 * Theme.s24 + Theme.s16

        MouseArea { anchors.fill: parent } // swallow taps inside the card

        Item {
            id: header
            x: Theme.s24; y: Theme.s24
            width: parent.width - 2 * Theme.s24
            height: 64
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Settings")
                color: Theme.textPrimary
                font.pixelSize: Theme.typeTitle
            }
            Rectangle {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: 64; height: 64
                radius: Theme.radiusControl
                color: closeMa.pressed ? Theme.surfaceRaised : "transparent"
                Icon {
                    anchors.centerIn: parent
                    glyph: Theme.iXmark
                    color: Theme.textPrimary
                    font.pixelSize: Theme.iconSize
                    width: Theme.iconSize; height: Theme.iconSize
                }
                MouseArea {
                    id: closeMa
                    objectName: "widgetPickerClose"
                    anchors.fill: parent
                    onClicked: root.close()
                }
            }
        }

        Column {
            id: list
            x: Theme.s24
            y: header.y + header.height + Theme.s16
            width: parent.width - 2 * Theme.s24
            spacing: Theme.s8

            Repeater {
                model: root.entries
                delegate: Rectangle {
                    id: rowItem
                    required property var modelData
                    readonly property bool toggleable: modelData.toggleable !== false
                    readonly property bool on: toggleable && root.isOn(modelData)
                    width: list.width
                    height: Theme.touchMin + Theme.s16
                    radius: Theme.radiusControl
                    color: rowMa.pressed ? Theme.surfaceRaised : Theme.bgPage
                    border.color: Theme.hairline
                    border.width: 1

                    Icon {
                        x: Theme.s16
                        anchors.verticalCenter: parent.verticalCenter
                        glyph: modelData.glyph
                        color: (parent.on || !parent.toggleable) ? Theme.accent : Theme.textMuted
                        font.pixelSize: Theme.iconSize
                        width: Theme.iconSize; height: Theme.iconSize
                    }
                    Text {
                        x: Theme.s16 + Theme.iconSize + Theme.s16
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.label
                        color: Theme.textPrimary
                        font.pixelSize: Theme.typeBody
                    }
                    ToggleSwitch {
                        visible: rowItem.toggleable
                        anchors.right: parent.right
                        anchors.rightMargin: Theme.s16
                        anchors.verticalCenter: parent.verticalCenter
                        on: rowItem.on
                    }
                    MouseArea {
                        id: rowMa
                        objectName: "widgetToggle-" + parent.modelData.name
                        anchors.fill: parent
                        onClicked: {
                            if (parent.toggleable)
                                layoutService.setWidgetVisible(parent.modelData.name, !parent.on)
                            else
                                root.settingsRequested(parent.modelData.name)
                        }
                    }
                    // Gear -> this widget's settings page (own touch target).
                    Rectangle {
                        visible: rowItem.toggleable && modelData.hasSettings !== false
                        anchors.right: parent.right
                        anchors.rightMargin: Theme.s16 + 64 + Theme.s8
                        anchors.verticalCenter: parent.verticalCenter
                        width: 56; height: Theme.touchMin
                        radius: Theme.radiusControl
                        color: gearMa.pressed ? Theme.surfaceRaised : "transparent"
                        Icon {
                            anchors.centerIn: parent
                            glyph: Theme.iGear
                            color: Theme.textSecondary
                            font.pixelSize: Theme.iconSize
                            width: Theme.iconSize; height: Theme.iconSize
                        }
                        MouseArea {
                            id: gearMa
                            objectName: "widgetSettingsButton-" + rowItem.modelData.name
                            anchors.fill: parent
                            onClicked: root.settingsRequested(rowItem.modelData.name)
                        }
                    }
                }
            }
        }
    }
}
