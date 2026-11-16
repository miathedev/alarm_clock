// AlarmWidget.qml: Fullscreen overlay while an alarm rings.
import QtQuick

// Fullscreen alarm overlay ("takes over the screen" while an alarm rings).
// One bright element carries the screen: the bell + STOP, everything else is
// quiet ink. No glow - the bell pulses its SCALE, not a shadow.
//
// Flow (wired in Main.qml via AlarmService::alarmTriggered -> trigger(id)):
//   trigger(id)  -> show overlay, wake the panel, start the alarm's sound
//                  looping via SoundService
//   STOP / close -> stop the sound, DISARM the alarm (setEnabled(id,false)),
//                  hide, emit stopped(id)
Rectangle {
    id: root


    visible: false
    color: Theme.bgDeepest

    /// The alarm currently shown (0 = none). (QML has no quint64 - ids are
    /// small monotonic numbers, int is plenty.)
    property int alarmId: 0

    readonly property string defaultBeep: "qrc:/sounds/alarm.wav"
    property bool usingFallback: false

    /// Emitted when the alarm was dismissed via STOP (carries the alarm id) -
    /// for listeners outside this widget (logging, ...).
    signal stopped(int alarmId)

    /// Called from Main.qml's Connections on AlarmService::alarmTriggered.
    function trigger(id) {
        alarmId = id
        var a = alarmService.getAlarm(id)
        if (a.id === 0)
            return // alarm was removed in the meantime - nothing to show
        alarmLabel.text = a.label.length > 0 ? a.label : qsTr("Alarm")
        // The alarm may repeat on several weekdays: show TODAY's weekday + the local time.
        var localTime = timeZone.toLocalTimeOfDays(a.weekdaysUtc, a.timeUtc)
        timeLabel.text = timeZone.getWeekdayName(timeZone.getTodayLocalWeekday()) + "  "
                         + Qt.formatTime(localTime, "HH:mm")
        soundError.text = ""
        visible = true
        backlight.poke() // wake the panel if it was idle-blanked
        keepAwake.start() // don't let the screen blank while the alarm rings
        pulse.start()
        // An alarm must never be silent: no sound chosen -> the built-in beep.
        usingFallback = a.soundSource.length === 0
        soundService.play(usingFallback ? defaultBeep : a.soundSource)
    }

    /// STOP button / close: stop sound + acknowledge the alarm (one-shot -> disarmed) + hide.
    function closeAlarm() {
        soundService.stop()
        alarmService.acknowledge(alarmId) // one-day alarm: disarmed; repeating alarm: stays armed
        visible = false
        keepAwake.stop()
        pulse.stop()
        bellScale = 1.0
        root.stopped(alarmId)
        alarmId = 0
    }

    property real bellScale: 1.0

    // Pulse: scale the bell between 1.0 and 1.12 - motion, not glow.
    SequentialAnimation {
        id: pulse
        running: false
        loops: Animation.Infinite
        NumberAnimation {
            target: root
            property: "bellScale"
            from: 1.0
            to: 1.12
            duration: 500
            easing.type: Easing.InOutQuad
        }
        NumberAnimation {
            target: root
            property: "bellScale"
            from: 1.12
            to: 1.0
            duration: 500
            easing.type: Easing.InOutQuad
        }
    }

    // While the alarm is visible, keep the panel awake (poke resets the
    // idle-blank timer of BacklightService).
    Timer {
        id: keepAwake
        interval: 30000
        repeat: true
        onTriggered: backlight.poke()
    }

    // Playback problems (missing codec, unreachable stream, no audio device)
    // arrive async - show them so a silent alarm is debuggable on the Pi.
    Connections {
        target: soundService
        function onError(message) {
            // The chosen file is missing/unplayable -> fall back to the beep
            // instead of ringing silently.
            if (root.visible && !root.usingFallback) {
                root.usingFallback = true
                soundService.play(root.defaultBeep)
            }
            soundError.text = message
        }
    }

    // Any touch on the overlay counts as activity too.
    MouseArea {
        anchors.fill: parent
        onPressed: backlight.poke()
    }

    Column {
        anchors.centerIn: parent
        width: root.width
        spacing: Theme.s48

        Text {
            id: timeLabel
            anchors.horizontalCenter: parent.horizontalCenter
            width: root.width - 48
            height: 80
            color: Theme.textSecondary
            font.pixelSize: Theme.typeTitle
            fontSizeMode: Text.Fit
            minimumPixelSize: 24
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }

        Icon {
            anchors.horizontalCenter: parent.horizontalCenter
            glyph: Theme.iBell
            color: Theme.negative
            font.pixelSize: 160
            width: 200
            height: 200
            transform: Scale { origin.x: 100; origin.y: 100; xScale: root.bellScale; yScale: root.bellScale }
        }

        Text {
            id: alarmLabel
            anchors.horizontalCenter: parent.horizontalCenter
            width: root.width - 48
            height: 120
            text: qsTr("Alarm")
            color: Theme.textPrimary
            font.pixelSize: 64
            font.bold: true
            fontSizeMode: Text.Fit
            minimumPixelSize: 32
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            wrapMode: Text.Wrap
        }

        // The one bright element: STOP in the alarm red.
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: root.width - 96
            height: 160
            radius: Theme.radiusCard
            color: stopMa.pressed ? Qt.darker(Theme.negative, 1.2) : Theme.negative
            opacity: stopMa.pressed ? 0.8 : 1.0

            Row {
                anchors.centerIn: parent
                spacing: Theme.s16

                Icon {
                    glyph: Theme.iStop
                    color: Theme.onDanger
                    font.pixelSize: 40
                    width: 40
                    height: 40
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("STOP")
                    color: Theme.onDanger
                    font.pixelSize: 64
                    font.bold: true
                }
            }

            MouseArea {
                id: stopMa
                anchors.fill: parent
                onClicked: root.closeAlarm()
            }
        }

        Text {
            id: soundError
            anchors.horizontalCenter: parent.horizontalCenter
            width: root.width - 64
            height: 80
            visible: text.length > 0
            text: ""
            color: Theme.negative
            font.pixelSize: Theme.typeMeta
            fontSizeMode: Text.Fit
            minimumPixelSize: 12
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            wrapMode: Text.Wrap
        }
    }
}
