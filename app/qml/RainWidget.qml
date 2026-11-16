// RainWidget.qml: Rain sound card with timer.
import QtQuick

// Rain sound card: plays a rain recording (looped) for a fixed time
// (default 60 min) after START, then stops by itself. STOP ends it early.
// The sound files come from `rainSounds` (SoundLibrary: bundled files + the
// user's /data/rain), playback uses the dedicated `rainService`
// (a SoundService instance, independent of alarm and radio).
// Settings (WidgetSettings): rain/sound = file name, rain/minutes = duration.
MediaCard {
    id: root
    objectName: "rainWidget"


    icon: Theme.iCloudRain
    active: running
    objectNamePrefix: "rain"
    playKind: "start"
    statusIsError: errorText !== ""
    statusText: errorText !== "" ? errorText
                : (sound ? sound.name : qsTr("No rain sounds found"))
                  + (running ? "  -  " + qsTr("stops in %1").arg(Format.mmss(remaining)) : "")
    onPlayRequested: start()
    onStopRequested: stop()
    onNextRequested: step(1)
    onPreviousRequested: step(-1)

    readonly property var sounds: rainSounds.sounds
    readonly property string soundFile: appSettings.rainSound
    readonly property int minutes: appSettings.rainMinutes
    readonly property int soundIndex: {
        for (let i = 0; i < sounds.length; i++)
            if (sounds[i].file === soundFile)
                return i
        return sounds.length > 0 ? 0 : -1 // unknown/removed file -> first one
    }
    readonly property var sound: soundIndex >= 0 ? sounds[soundIndex] : null
    /// Seconds left of the running session (0 = not running).
    property int remaining: 0
    readonly property bool running: remaining > 0
    property string errorText: ""

    function start() {
        errorText = ""
        if (!sound) {
            errorText = qsTr("No rain sounds found")
            return
        }
        rainService.play(sound.url)
        remaining = minutes * 60
    }
    function stop() {
        remaining = 0
        rainService.stop()
    }
    function toggle() { running ? stop() : start() }
    function selectSound(file) {
        appSettings.rainSound = file
        if (running)
            Qt.callLater(start) // restart with the new sound, full duration
    }
    function step(delta) {
        if (sounds.length === 0)
            return
        selectSound(sounds[(soundIndex + delta + sounds.length) % sounds.length].file)
    }
    Connections {
        target: rainService
        function onError(message) { root.errorText = message; root.stop() }
    }

    // Counts down while running, at 0 the sound stops.
    Timer {
        interval: 1000
        repeat: true
        running: root.running
        onTriggered: {
            root.remaining--
            if (root.remaining <= 0)
                root.stop()
        }
    }

}
