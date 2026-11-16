// StepperColumn.qml: one number (hour or minute) between an up and a down button.
import QtQuick

Column {
    id: col
    property int value: 0
    property int step: 1
    property int modulus: 60
    signal changed(int v)
    spacing: Theme.s8

    ChevronButton {
        glyph: Theme.iChevronUp
        onClicked: col.changed((col.value + col.step) % col.modulus)
    }
    Text {
        width: 72
        height: 64
        text: Format.pad2(col.value)
        color: Theme.textPrimary
        font.pixelSize: 48
        font.bold: true
        horizontalAlignment: Text.AlignHCenter
    }
    ChevronButton {
        glyph: Theme.iChevronDown
        onClicked: col.changed((col.value + col.modulus - col.step) % col.modulus)
    }
}
