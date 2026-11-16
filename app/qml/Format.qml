// Format.qml: shared formatting and conversion helpers (singleton).
pragma Singleton
import QtQuick

QtObject {
    function pad2(n) {
        return (n < 10 ? "0" : "") + n
    }
    /// Minutes since midnight as "HH:MM".
    function hhmm(minutes) {
        return pad2(Math.floor(minutes / 60)) + ":" + pad2(minutes % 60)
    }
    /// Seconds as "M:SS".
    function mmss(seconds) {
        return Math.floor(seconds / 60) + ":" + pad2(seconds % 60)
    }
    /// Slider level 0..1 to backlight percent 1..100.
    function levelToPercent(level) {
        return Math.round(1 + 99 * level)
    }
    /// Slider level 0..1 is the perceived loudness, the audio gain is its square.
    function levelToGain(level) {
        return level * level
    }
}
