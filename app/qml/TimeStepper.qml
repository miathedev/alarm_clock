// TimeStepper.qml: hour and minute with chevron buttons above and below.
import QtQuick

// Shows `hour` and `minute` (bind them) and reports the wanted new values with
// hourEdited / minuteEdited, it never assigns its own properties (keeps bindings alive).
Row {
    id: stepper
    property int hour: 7
    property int minute: 0
    property int minuteStep: 5
    signal hourEdited(int h)
    signal minuteEdited(int m)

    spacing: Theme.s24
    height: 176

    StepperColumn {
        value: stepper.hour
        modulus: 24
        onChanged: function (v) { stepper.hourEdited(v) }
    }
    Text {
        anchors.verticalCenter: parent.verticalCenter
        text: ":"
        color: Theme.textMuted
        font.pixelSize: 48
        font.bold: true
    }
    StepperColumn {
        value: stepper.minute
        step: stepper.minuteStep
        onChanged: function (v) { stepper.minuteEdited(v) }
    }
}
