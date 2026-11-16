// SettingsTextField.qml: Touch text field for the settings pages.
import QtQuick

// Touch text field: tapping it asks the host (WidgetSettings) to open the
// on-screen keyboard for this field (activated), a hardware keyboard works as
// well (Return = submitted).
Rectangle {
    id: root


    property alias text: input.text
    property alias input: input
    property string placeholder: ""
    /// true: emit submitted() 700 ms after the last edit (no Return needed) -
    /// for harmless settings only (not for fields that trigger a network search).
    property bool autoSubmit: false

    /// Return pressed (hardware or on-screen) or the page was closed.
    signal submitted(string text)
    /// Field tapped - the host shows the keyboard and routes keys to `input`.
    signal activated(Item field)

    height: Theme.touchMin
    radius: Theme.radiusControl
    color: Theme.surfaceRaised
    border.color: input.activeFocus ? Theme.accent : Theme.hairline
    border.width: 1

    TextInput {
        id: input
        anchors.fill: parent
        anchors.margins: Theme.s16
        verticalAlignment: TextInput.AlignVCenter
        color: Theme.textPrimary
        font.pixelSize: Theme.typeBody
        clip: true
        inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
        onAccepted: root.submitted(text)
        onTextChanged: if (root.autoSubmit && activeFocus) autoTimer.restart() // also fires for OSK insert()
    }
    Timer {
        id: autoTimer
        interval: 700
        onTriggered: root.submitted(input.text)
    }
    Text {
        anchors.fill: input
        verticalAlignment: Text.AlignVCenter
        visible: input.text.length === 0
        text: root.placeholder
        color: Theme.textMuted
        font.pixelSize: Theme.typeBody
        elide: Text.ElideRight
    }
    MouseArea {
        anchors.fill: parent
        onPressed: {
            backlight.poke()
            input.forceActiveFocus()
            input.cursorPosition = input.length
            root.activated(root)
        }
    }
}
