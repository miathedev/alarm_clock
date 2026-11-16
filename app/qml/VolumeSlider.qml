// VolumeSlider.qml: Touch slider from 0 to 1.
import QtQuick

// Touch slider 0..1 (own input handling, no Qt Quick Controls on EGLFS).
// `value` is the PERCEIVED loudness, Main.qml maps it to the linear gain of
// the QAudioOutput (value^2), so the lower half of the track is usable.
// `moved(v)` fires while dragging, the owner stores the value.
Item {
    id: root


    property real value: 0.5
    signal moved(real v)
    signal released()

    implicitHeight: Theme.touchMin
    height: implicitHeight

    readonly property real trackInset: handle.width / 2

    Rectangle { // track
        id: track
        x: root.trackInset
        width: parent.width - 2 * root.trackInset
        height: 12
        radius: height / 2
        anchors.verticalCenter: parent.verticalCenter
        color: Theme.surfaceRaised
        Rectangle { // filled part
            width: handle.x + handle.width / 2 - root.trackInset
            height: parent.height
            radius: parent.radius
            color: Theme.accent
        }
    }
    Rectangle {
        id: handle
        width: 44; height: 44
        radius: width / 2
        anchors.verticalCenter: parent.verticalCenter
        x: root.trackInset - width / 2 + root.value * track.width
        color: Theme.accent
        border.color: Theme.accentInk
        border.width: 2
    }

    MouseArea {
        anchors.fill: parent
        preventStealing: true // a surrounding Flickable must not scroll while dragging
        function setFromX(mx) {
            const v = Math.max(0, Math.min(1, (mx - root.trackInset) / track.width))
            root.moved(v)
        }
        onPressed: function (m) { backlight.poke(); setFromX(m.x) }
        onPositionChanged: function (m) { setFromX(m.x) }
        onReleased: root.released()
    }
}
