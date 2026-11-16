// RadioWidget.qml: Internet radio card.
import QtQuick

// Internet radio card: station name + prev / play-stop / next buttons.
// Playback goes through the dedicated `radioService` (a SoundService instance,
// separate from the alarm sound). The list lives in layoutService (radio/stations)
// with built-in defaults, WidgetSettings edits it.
//
// Used inside a FlowWidget, the buttons
// receive their own touches, a tap on the background goes to FlowWidget.tapped.
MediaCard {
    id: root
    objectName: "radioWidget"


    icon: Theme.iRadio
    active: playing
    objectNamePrefix: "radio"
    playKind: "play"
    statusIsError: errorText !== ""
    statusText: errorText !== "" ? errorText : station.name
    onPlayRequested: play()
    onStopRequested: stop()
    onNextRequested: step(1)
    onPreviousRequested: step(-1)

    // Built-in stations. `uuid` = radio-browser.info id: the current stream URL
    // is looked up at play time (many streams use expiring session tokens).
    // `url` is the fallback. The user's list lives in layoutService settings
    // (radio/stations) - edited in WidgetSettings (search + remove).
    readonly property var defaultStations: [
        { name: "80s80s", uuid: "1b762b21-2ec6-412a-a231-fa34a96f4f99",
          url: "http://streams.80s80s.de/web/mp3-192/play.m3u" },
        { name: "SomaFM Groove Salad", uuid: "", url: "https://ice1.somafm.com/groovesalad-128-mp3" },
        { name: "Deutschlandfunk", uuid: "", url: "https://st01.sslstream.dlf.de/dlf/01/128/mp3/stream.mp3" },
        { name: "SomaFM Drone Zone", uuid: "", url: "https://ice1.somafm.com/dronezone-128-mp3" }
    ]
    property var stations: defaultStations
    property int stationIndex: 0
    readonly property var station: stations[Math.min(stationIndex, stations.length - 1)]
    readonly property bool playing: radioService.playing
    property string errorText: ""
    // uuid whose stream URL is being looked up (cleared by stop()).
    property string pendingUuid: ""

    function loadStations() {
        const saved = appSettings.radioStations
        stations = (saved && saved.length > 0) ? saved : defaultStations
        if (stationIndex >= stations.length)
            stationIndex = 0
    }
    function saveStations(list) {
        appSettings.radioStations = list
    }
    function hasStation(uuid, url) {
        return stations.some(function (s) { return (uuid && s.uuid === uuid) || s.url === url })
    }
    function addStation(st) {
        if (hasStation(st.uuid, st.url))
            return
        saveStations(stations.concat([{ name: st.name, uuid: st.uuid || "", url: st.url }]))
    }
    function removeStation(i) {
        if (stations.length <= 1)
            return
        const wasCurrent = (i === stationIndex)
        const list = stations.slice()
        list.splice(i, 1)
        if (i < stationIndex)
            stationIndex--
        if (wasCurrent && playing)
            stop()
        saveStations(list)
    }
    function selectStation(i) {
        stationIndex = i
        if (playing)
            play()
    }

    function play() {
        errorText = ""
        const st = station
        if (st.uuid) {
            pendingUuid = st.uuid
            radioBrowser.resolve(st.uuid)
        } else {
            pendingUuid = ""
            radioService.play(st.url)
        }
    }
    function stop() {
        pendingUuid = ""
        radioService.stop()
    }
    function step(delta) {
        stationIndex = (stationIndex + delta + stations.length) % stations.length
        if (playing || pendingUuid !== "")
            play()
    }

    Component.onCompleted: loadStations()
    Connections {
        target: layoutService
        function onWidgetSettingChanged(name, key) {
            if (name === "radio" && key === "stations")
                root.loadStations()
        }
    }
    Connections {
        target: radioBrowser
        function onResolved(uuid, url) {
            if (uuid !== root.pendingUuid)
                return // stopped or another station selected meanwhile
            root.pendingUuid = ""
            radioService.play(url)
        }
        function onResolveFailed(uuid, message) {
            if (uuid !== root.pendingUuid)
                return
            root.pendingUuid = ""
            if (root.station.url)
                radioService.play(root.station.url) // fall back to the stored URL
            else
                root.errorText = message
        }
    }

    Connections {
        target: radioService
        function onError(message) { root.errorText = message }
    }

}
