// WeatherCode.qml: WMO weather code (Open-Meteo) to glyph and German text (singleton).
pragma Singleton
import QtQuick

QtObject {
    function info(code) {
        if (code === 0) return { icon: Theme.iSun, text: qsTr("Sunny") }
        if (code <= 2) return { icon: Theme.iCloudSun, text: qsTr("Fair") }
        if (code === 3) return { icon: Theme.iCloud, text: qsTr("Cloudy") }
        if (code === 45 || code === 48) return { icon: Theme.iSmog, text: qsTr("Fog") }
        if (code >= 51 && code <= 57) return { icon: Theme.iCloudRain, text: qsTr("Drizzle") }
        if (code >= 61 && code <= 67) return { icon: Theme.iCloudRain, text: qsTr("Rain") }
        if ((code >= 71 && code <= 77) || code === 85 || code === 86)
            return { icon: Theme.iSnow, text: qsTr("Snow") }
        if (code >= 80 && code <= 82) return { icon: Theme.iShowers, text: qsTr("Showers") }
        if (code >= 95) return { icon: Theme.iBolt, text: qsTr("Thunderstorm") }
        return { icon: Theme.iCloud, text: qsTr("Overcast") }
    }
}
