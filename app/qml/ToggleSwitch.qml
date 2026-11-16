// ToggleSwitch.qml: On/off switch.
import QtQuick

// Visual on/off switch (no input handling - the surrounding row owns the
// MouseArea). Used by WidgetPicker and WidgetSettings.
Rectangle {
    id: root


    property bool on: false

    width: 64
    height: 36
    radius: height / 2
    color: on ? Theme.accent : Theme.surfaceRaised

    Rectangle {
        width: root.height - 8
        height: width
        radius: width / 2
        y: 4
        x: root.on ? root.width - width - 4 : 4
        color: root.on ? Theme.accentInk : Theme.textMuted
        Behavior on x { NumberAnimation { duration: 120 } }
    }
}
