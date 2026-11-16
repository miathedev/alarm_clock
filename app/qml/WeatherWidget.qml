// WeatherWidget.qml: Weather card.
import QtQuick

// Weather card for the start page. Live data comes from the C++ WeatherService
// (Open-Meteo, place name from the widget settings). "Demo mode" (settings)
// switches to hardcoded demo values: DEMO badge, and a tap cycles through the
// demo conditions (nextCondition()) to preview every icon. In live mode a tap
// reloads the data.
//
// Look: Theme tokens (ink ramp), one card + hairline divider, FA icons,
// no emojis.
Card {
    id: root
    objectName: "weatherWidget"


    implicitHeight: 360
    // clip: nothing (temperature, meta row, forecast) may ever paint outside
    // the card - all texts additionally use fontSizeMode: Text.Fit with fixed
    // widths, so long values shrink instead of breaking out.

    //--- displayed values (demo data, or filled from weatherService) -----------
    property string location: qsTr("Home")
    // Demo mode (weather settings): fake values + DEMO badge + tap cycles the
    // demo conditions. Off (default) = live data from weatherService.
    property bool demo: false
    property int temperature: 21 //  degC
    property int feelsLike: 20 //  degC
    property string conditionText: qsTr("Sunny")
    property string conditionIcon: Theme.iSun
    property int windKmh: 12
    property int humidity: 40 // %
    // Forecast entries: { day, icon, high, low }. Live: day names come from the
    // service, the demo list below has fixed German short names.
    readonly property var demoForecast: [
        { day: "Mon", icon: Theme.iCloudSun, high: 16, low: 7 },
        { day: "Tue", icon: Theme.iCloudRain, high: 12, low: 6 },
        { day: "Wed", icon: Theme.iSun, high: 18, low: 8 },
        { day: "Thu", icon: Theme.iCloud, high: 15, low: 9 }
    ]
    property var forecast: demoForecast

    // Demo conditions cycled by tapping the card. Entry 0 matches the property
    // defaults above (applied again in Component.onCompleted).
    readonly property var demoConditions: [
        { icon: Theme.iSun, text: qsTr("Sunny"), temp: 21, feels: 20, wind: 12, hum: 40 },
        { icon: Theme.iCloud, text: qsTr("Cloudy"), temp: 14, feels: 12, wind: 18, hum: 70 },
        { icon: Theme.iCloudRain, text: qsTr("Rain"), temp: 11, feels: 10, wind: 24, hum: 88 },
        { icon: Theme.iBolt, text: qsTr("Thunderstorm"), temp: 19, feels: 19, wind: 42, hum: 81 },
        { icon: Theme.iSnow, text: qsTr("Snow"), temp: -2, feels: -6, wind: 15, hum: 92 },
        { icon: Theme.iSmog, text: qsTr("Fog"), temp: 4, feels: 3, wind: 5, hum: 96 }
    ]
    property int conditionIndex: 0

    function applyCondition(i) {
        const c = demoConditions[i]
        conditionIcon = c.icon
        conditionText = c.text
        temperature = c.temp
        feelsLike = c.feels
        windKmh = c.wind
        humidity = c.hum
    }
    function nextCondition() {
        conditionIndex = (conditionIndex + 1) % demoConditions.length
        applyCondition(conditionIndex)
    }
    // Live data present (or demo mode) -> the numbers are meaningful.
    readonly property bool hasData: demo || weatherService.hasData
    // Shown instead of the condition text while there is no data yet.
    readonly property string statusText: weatherService.loading ? qsTr("Loading ...")
        : (weatherService.error !== "" ? weatherService.error
           : (weatherService.location === "" ? qsTr("Choose a place in the settings") : qsTr("No data")))

    function applyLive() {
        const d = weatherService.data
        if (!weatherService.hasData) {
            forecast = []
            return
        }
        const info = WeatherCode.info(d.code)
        conditionIcon = info.icon
        conditionText = info.text
        temperature = d.temperature
        feelsLike = d.feelsLike
        windKmh = d.windKmh
        humidity = d.humidity
        forecast = d.forecast.map(function (f) {
            return { day: f.day, icon: WeatherCode.info(f.code).icon, high: f.high, low: f.low }
        })
    }
    // Place + mode come from the weather settings page.
    function loadSettings() {
        const loc = appSettings.weatherLocation
        location = loc !== "" ? loc : qsTr("Home")
        demo = appSettings.weatherDemo
        weatherService.location = demo ? "" : loc // demo: no network
        if (demo) {
            forecast = demoForecast
            applyCondition(conditionIndex)
        } else {
            applyLive()
        }
    }
    Connections {
        target: weatherService
        function onDataChanged() { if (!root.demo) root.applyLive() }
    }
    Connections {
        target: layoutService
        function onWidgetSettingChanged(name) {
            if (name === "weather")
                root.loadSettings()
        }
    }
    Component.onCompleted: {
        applyCondition(conditionIndex)
        loadSettings()
    }

    //--- layout --------------------------------------------------------------
    Column {
        anchors.fill: parent
        anchors.margins: Theme.s24
        spacing: Theme.s12

        // Header: location left, "Demo" badge right (marks the fake data).
        Item {
            width: parent.width
            height: 28

            Row {
                spacing: Theme.s8
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter

                Icon {
                    glyph: Theme.iLocationDot
                    color: Theme.textMuted
                    font.pixelSize: Theme.iconSize
                    width: Theme.iconSize
                    height: Theme.iconSize
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    text: (!root.demo && weatherService.hasData) ? weatherService.resolvedName : root.location
                    color: Theme.textSecondary
                    font.pixelSize: Theme.typeMeta
                    anchors.verticalCenter: parent.verticalCenter
                }
            }

            Rectangle {
                visible: root.demo
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: demoBadgeText.width + 16
                height: 28
                radius: 8
                color: "transparent"
                border.color: Theme.hairline
                border.width: 1

                Text {
                    id: demoBadgeText
                    anchors.centerIn: parent
                    text: qsTr("DEMO")
                    color: Theme.textMuted
                    font.pixelSize: 16
                }
            }
        }

        // Main row: condition icon + big temperature + condition text.
        Item {
            width: parent.width
            height: 120

            Icon {
                glyph: root.conditionIcon
                color: Theme.accent
                font.pixelSize: Theme.iconSizeXl
                width: Theme.iconSizeXl
                height: Theme.iconSizeXl
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
            }
            Text {
                id: tempText
                anchors.left: parent.left
                anchors.leftMargin: Theme.iconSizeXl + Theme.s16
                width: 160
                height: parent.height
                text: root.hasData ? root.temperature + "\u00b0" : "-"
                color: Theme.textPrimary
                font.pixelSize: Theme.typeTemp
                font.bold: true
                fontSizeMode: Text.Fit
                minimumPixelSize: 40
                horizontalAlignment: Text.AlignLeft
                verticalAlignment: Text.AlignVCenter
            }
            Text {
                anchors.left: tempText.right
                anchors.leftMargin: Theme.s12
                anchors.right: parent.right
                height: parent.height
                text: root.hasData ? root.conditionText : root.statusText
                color: Theme.textPrimary
                font.pixelSize: Theme.typeTitle
                fontSizeMode: Text.Fit
                minimumPixelSize: 16
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
            }
        }

        // Meta row: feels-like, wind, humidity. Fixed text widths + Fit so the
        // row can never exceed the card width (e.g. "Feels like -6 deg", "42 km/h").
        Row {
            width: parent.width
            height: 28
            spacing: Theme.s16

            Row {
                spacing: Theme.s8
                anchors.verticalCenter: parent.verticalCenter
                Icon {
                    glyph: Theme.iThermo
                    color: Theme.textSecondary
                    font.pixelSize: Theme.iconSize
                    width: Theme.iconSize
                    height: Theme.iconSize
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    width: 128
                    height: parent.height
                    text: root.hasData ? qsTr("Feels like %1\u00b0").arg(root.feelsLike) : qsTr("Feels like -")
                    color: Theme.textSecondary
                    font.pixelSize: Theme.typeMeta
                    fontSizeMode: Text.Fit
                    minimumPixelSize: 16
                    verticalAlignment: Text.AlignVCenter
                }
            }
            Row {
                spacing: Theme.s8
                anchors.verticalCenter: parent.verticalCenter
                Icon {
                    glyph: Theme.iWind
                    color: Theme.textSecondary
                    font.pixelSize: Theme.iconSize
                    width: Theme.iconSize
                    height: Theme.iconSize
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    width: 84
                    height: parent.height
                    text: root.hasData ? qsTr("%1 km/h").arg(root.windKmh) : "-"
                    color: Theme.textSecondary
                    font.pixelSize: Theme.typeMeta
                    fontSizeMode: Text.Fit
                    minimumPixelSize: 16
                    verticalAlignment: Text.AlignVCenter
                }
            }
            Row {
                spacing: Theme.s8
                anchors.verticalCenter: parent.verticalCenter
                Icon {
                    glyph: Theme.iDroplet
                    color: Theme.textSecondary
                    font.pixelSize: Theme.iconSize
                    width: Theme.iconSize
                    height: Theme.iconSize
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    width: 52
                    height: parent.height
                    text: root.hasData ? qsTr("%1 %").arg(root.humidity) : "-"
                    color: Theme.textSecondary
                    font.pixelSize: Theme.typeMeta
                    fontSizeMode: Text.Fit
                    minimumPixelSize: 16
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }

        // Hairline divider.
        Rectangle {
            width: parent.width
            height: 1
            color: Theme.hairline
        }

        // 4-day forecast strip.
        Item {
            id: forecastRow
            width: parent.width
            height: 84

            Repeater {
                objectName: "forecastRepeater"
                model: root.forecast

                delegate: Item {
                    required property var modelData
                    required property int index

                    // A Repeater does NOT lay out its items - position each
                    // column explicitly.
                    x: index * (forecastRow.width / 4)
                    width: forecastRow.width / 4
                    height: forecastRow.height

                    Column {
                        anchors.fill: parent
                        spacing: 4

                        Text {
                            width: parent.width
                            height: 24
                            text: modelData.day
                            color: Theme.textMuted
                            font.pixelSize: Theme.typeMeta
                            horizontalAlignment: Text.AlignHCenter
                        }
                        Icon {
                            glyph: modelData.icon
                            color: Theme.textSecondary
                            font.pixelSize: Theme.iconSize
                            width: Theme.iconSize
                            height: Theme.iconSize
                            anchors.horizontalCenter: parent.horizontalCenter
                        }
                        Text {
                            width: parent.width
                            height: 24
                            text: modelData.high + "\u00b0 / " + modelData.low + "\u00b0"
                            color: Theme.textSecondary
                            font.pixelSize: Theme.typeMeta
                            fontSizeMode: Text.Fit
                            minimumPixelSize: 12
                            horizontalAlignment: Text.AlignHCenter
                        }
                    }
                }
            }
        }
    }

    // NOTE: no own MouseArea here - when the card is wrapped in a
    // DraggableWidget (Main.qml), that wrapper owns the touch: drag = move,
    // short tap = tapped() -> Main.qml calls nextCondition() to cycle the demo
    // conditions. (An inner MouseArea would swallow the drag events.)
}
