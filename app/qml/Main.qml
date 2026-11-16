// Main.qml: Clock face and wiring of all services.
import QtQuick

// Portrait clock face for the Waveshare 8.8" DSI display (hardware: 480 x 1920).
// Window behavior:
//   * Pi (EGLFS/linuxfb): fullscreen on the DSI panel, the image pins the
//     panel mode to 480x1920 (kernel cmdline video=DSI-1:480x1920@60), so the
//     window is exactly the hardware resolution.
//   * Desktop: a "floating" kiosk window - frameless, always-on-top, fixed
//     size (minimum == maximum, not resizable). On X11 the window type is
//     Qt.Tool (_NET_WM_WINDOW_TYPE_UTILITY): i3 and other EWMH WMs auto-float
//     UTILITY/DIALOG/SPLASH windows, so under i3 it spawns floating WITHOUT
//     any user config (i3 manage.c floats those types), the frameless hint
//     also removes the i3 border (MOTIF decorations=0). Window size = 480x1920
//     when the screen can show it, otherwise scaled down to fit the screen
//     (aspect 1:4 kept, UI scaled along) - a fixed 480x1920 window on a
//     smaller screen would overflow and cover the whole screen height.
//
// Layout: clock face in the main area, BarWidget (menu) pinned to the bottom,
// AlarmConfigureWidget and AlarmWidget as fullscreen overlays on top.
//
// Wiring (composition root on the QML side): AlarmService::alarmTriggered ->
// AlarmWidget.trigger(id). The AlarmWidget itself starts/stops the sound via
// SoundService and disarms the alarm when closed - the services stay
// decoupled, the callback is the only bridge.
//
// All text uses fontSizeMode: Text.Fit with a fixed width so nothing can
// overflow the 480 px panel, regardless of locale/font (measured in DejaVu
// Sans: "23:59" at 216 px bold is ~688 px wide, German long dates ~681 px at
// 44 px - both get auto-shrunk to fit).
Window {
    id: root


    //--- window size ---------------------------------------------------------
    // The kiosk panel is 480 x 1920 (logical px). On the Pi (EGLFS/linuxfb)
    // the window is fullscreen on the panel regardless. On a desktop WM the
    // window floats (see windowFlagsFor) at the panel size - but only when the
    // screen can actually show it, otherwise it is scaled down to fit the
    // screen with the 1:4 aspect preserved (the UI is scaled along via the
    // fixed-size `panel` item below). A fixed 480x1920 window on a smaller
    // screen would overflow and cover the whole screen height. Headless/test
    // platforms keep the exact panel size. min == max -> the WM cannot resize.
    readonly property int panelW: 480
    readonly property int panelH: 1920
    readonly property bool kioskPlatform: Qt.platform.pluginName === "eglfs"
                                           || Qt.platform.pluginName === "linuxfb"
    // Desktop: the window shows the panel at its PHYSICAL size 480x1920
    // (converted to logical px via the screen's devicePixelRatio - on a 4K@2x
    // screen that is 240x960 logical, so it fits and does not fill the screen
    // height). If even that does not fit, scale down to the screen (1:4 kept).
    // Kiosk (EGLFS: fullscreen on the panel anyway) and headless test platforms
    // keep the exact logical panel size 480x1920.
    function fittedSize(pluginName, availW, availH, dpr) {
        if (pluginName === "eglfs" || pluginName === "linuxfb"
            || pluginName === "offscreen" || pluginName === "minimal")
            return { w: panelW, h: panelH }
        const dw = panelW / dpr  // panel size in logical px
        const dh = panelH / dpr
        const s = Math.min(availW / dw, availH / dh, 1.0)
        return { w: Math.max(1, Math.round(dw * s)), h: Math.max(1, Math.round(dh * s)) }
    }
    // (QML Screen exposes width/height/devicePixelRatio - no availableGeometry
    // on QQuickScreenInfo in Qt 6.12, screen.width/height are already logical.)
    readonly property var winSize: fittedSize(Qt.platform.pluginName,
                                              screen ? screen.width : panelW,
                                              screen ? screen.height : panelH,
                                              screen ? screen.devicePixelRatio : 1)
    width: winSize.w
    height: winSize.h
    minimumWidth: winSize.w
    maximumWidth: winSize.w
    minimumHeight: winSize.h
    maximumHeight: winSize.h
    // Scale of the fixed 480x1920 UI panel relative to the window (1.0 when
    // the screen shows the panel 1:1).
    readonly property real panelScale: width / panelW

    //--- window flags ----------------------------------------------------------
    // On X11 (i3 etc.) Qt.Tool -> UTILITY window type -> the WM floats it
    // automatically, frameless -> no WM/i3 border, stays-on-top -> above
    // everything. (Testable via windowFlagsFor().)
    function windowFlagsFor(pluginName) {
        const type = pluginName === "xcb" ? Qt.Tool : Qt.Window
        return type | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
    }
    flags: windowFlagsFor(Qt.platform.pluginName)
    // Kiosk platforms render fullscreen (EGLFS ignores flags/size anyway and
    // fills the panel, whose mode the image pins to 480x1920). NOTE: do not
    // set `visibility` here - it conflicts with `visible` ("Conflicting
    // properties" warning), fullscreen is automatic on EGLFS.
    // Show only in Component.onCompleted: the WM reads window type + size
    // hints AT MAP TIME (i3 auto-floats UTILITY-type and fixed-size windows),
    // so flags/min/max must be applied before the window is mapped.
    visible: false
    // Volume settings (WidgetSettings -> "Volume"): slider value v is the
    // perceived loudness, the audio output gets v^2 (linear gain).
    function applyVolumes() {
        soundService.volume = Format.levelToGain(appSettings.volumeAlarm)
        radioService.volume = Format.levelToGain(appSettings.volumeRadio)
        rainService.volume = Format.levelToGain(appSettings.volumeRain)
    }
    // Brightness: automatic schedule (-1) or manual 1..100 % (slider 0..1).
    function applyBrightness() {
        backlight.dayPercent = Format.levelToPercent(appSettings.brightnessDayLevel)
        backlight.nightPercent = Format.levelToPercent(appSettings.brightnessNightLevel)
        backlight.nightStartMinute = appSettings.brightnessNightStart
        backlight.nightEndMinute = appSettings.brightnessNightEnd
        backlight.nightOff = appSettings.brightnessNightOff
        backlight.manualPercent = appSettings.brightnessAuto
            ? -1 : Format.levelToPercent(appSettings.brightnessLevel)
    }
    function applyRssUrl() {
        if (appSettings.rssUrl !== "")
            rssService.url = appSettings.rssUrl
    }
    Component.onCompleted: {
        applyVolumes()
        applyBrightness()
        applyRssUrl()
        visible = true
        if (Qt.application.arguments.indexOf("--debug-window") >= 0)
            console.log("[alarm-clock] platform=" + Qt.platform.pluginName
                        + " screen=" + (screen ? screen.width + "x" + screen.height : "?")
                        + " dpr=" + (screen ? screen.devicePixelRatio : "?")
                        + " winSize=" + JSON.stringify(winSize)
                        + " window=" + width + "x" + height
                        + " flags=" + flags
                        + " visibility=" + visibility)
    }
    title: qsTr("Alarm Clock")
    color: Theme.bgDeepest

    // Night dim + idle blank: driven by the C++ BacklightService (panel
    // backlight via /sys/class/backlight on the Pi, opacity dimming here).
    property real dimLevel: backlight.dimLevel

    // The whole kiosk UI lives in a fixed 480 x 1920 panel (the hardware
    // resolution), it is scaled to the actual window size (panelScale), so a
    // smaller desktop screen shows the complete UI instead of an overflowing
    // window.
    Item {
        id: panel
        width: root.panelW
        height: root.panelH
        scale: root.panelScale
        transformOrigin: Item.TopLeft
        anchors.top: parent.top
        anchors.left: parent.left

    // Any touch or mouse click = user activity: resets the idle-blank timer
    // and wakes the panel if it went dark. Declared FIRST so it sits at the
    // bottom of the stacking order - interactive items above it (buttons in
    // the bar / overlays) still receive their own events.
    MultiPointTouchArea {
        anchors.fill: parent
        onPressed: backlight.poke()
    }
    MouseArea {
        anchors.fill: parent
        onPressed: backlight.poke()
    }

    // Main area: clock face, everything above the bottom bar. The widgets
    // (clock, weather, radio, RSS) are FlowWidgets stacked in a Column (flowing
    // layout, no coordinates), layoutService persists which ones are shown.
    Item {
        id: mainArea
        objectName: "mainArea"
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: barWidget.top
        transform: Translate { id: pixelShift }

        // Loud failure banner: no RTC on the Pi 3B - until the first NTP
        // sync since boot, the time shown is unverified (fake-hwclock).
        // Fixed at the top of the main area (not a movable widget). Kept in
        // the layout (opacity only, no visible-toggle) so the clock face
        // doesn't jump when the flag flips, dimmed with the clock at night.
        Rectangle {
            id: ntpBanner
            anchors.top: parent.top
            anchors.topMargin: Theme.s16
            anchors.horizontalCenter: parent.horizontalCenter
            width: mainArea.width - 2 * Theme.pageMargin
            height: bannerRow.height + Theme.s24
            radius: Theme.radiusControl
            color: Theme.negative
            opacity: timeService.verified ? 0 : root.dimLevel
            Behavior on opacity { NumberAnimation { duration: 400 } }

            Row {
                id: bannerRow
                anchors.centerIn: parent
                width: parent.width - 2 * Theme.s16
                height: 40
                spacing: Theme.s12

                Icon {
                    glyph: Theme.iWarning
                    color: Theme.onDanger
                    font.pixelSize: 28
                    width: 28
                    height: 28
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    id: bannerText
                    width: parent.width - 40
                    height: 40
                    text: qsTr("Time not verified - waiting for NTP")
                    color: Theme.onDanger
                    font.pixelSize: 24
                    fontSizeMode: Text.Fit
                    minimumPixelSize: 10
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }

        // Flowing layout: the visible widgets stack top-to-bottom below the
        // NTP banner, hiding/showing a widget (WidgetPicker) reflows the rest,
        // and the page scrolls if everything together is taller than the area.
        Flickable {
            id: flick
            anchors.fill: parent
            anchors.topMargin: Theme.s16 + ntpBanner.height + Theme.s16
            contentWidth: width
            contentHeight: stack.height + Theme.pageMargin
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            Column {
                id: stack
                x: Theme.pageMargin
                width: flick.width - 2 * Theme.pageMargin
                spacing: Theme.s16
                opacity: root.dimLevel

                // Clock (date + time).
                FlowWidget {
                    id: clockWidget
                    widgetName: "clock"
                    readonly property bool showDate: appSettings.clockShowDate
                    width: stack.width
                    height: showDate ? 64 + 48 + 320 : 320

                    Column {
                        anchors.fill: parent
                        spacing: 48

                        Text {
                            visible: clockWidget.showDate
                            width: parent.width
                            height: 64
                            text: timeService.date
                            color: Theme.textSecondary
                            font.pixelSize: 44
                            fontSizeMode: Text.Fit
                            minimumPixelSize: 18
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        Text {
                            width: parent.width
                            height: 320
                            text: timeService.time
                            color: Theme.textPrimary
                            font.pixelSize: 200
                            font.bold: true
                            fontSizeMode: Text.Fit
                            minimumPixelSize: 48
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }

                // Weather card: live data from weatherService (or demo mode).
                FlowWidget {
                    widgetName: "weather"
                    width: stack.width
                    height: weatherCard.implicitHeight

                    WeatherWidget {
                        id: weatherCard
                        anchors.fill: parent
                    }
                    onTapped: weatherCard.demo ? weatherCard.nextCondition() : weatherService.refresh()
                }

                // Internet radio - hidden until enabled in the widget picker.
                FlowWidget {
                    widgetName: "radio"
                    shownByDefault: false
                    width: stack.width
                    height: radioCard.implicitHeight

                    RadioWidget {
                        id: radioCard
                        anchors.fill: parent
                    }
                }

                // Sleep mode button - hidden until enabled in the picker.
                FlowWidget {
                    widgetName: "sleep"
                    shownByDefault: false
                    width: stack.width
                    height: sleepCard.implicitHeight

                    SleepWidget {
                        id: sleepCard
                        anchors.fill: parent
                    }
                }

                // Rain sound (timer) - hidden until enabled in the picker.
                FlowWidget {
                    widgetName: "rain"
                    shownByDefault: false
                    width: stack.width
                    height: rainCard.implicitHeight

                    RainWidget {
                        id: rainCard
                        anchors.fill: parent
                    }
                }

                // RSS headlines - hidden until enabled, tap reloads the feed.
                FlowWidget {
                    widgetName: "rss"
                    shownByDefault: false
                    width: stack.width
                    height: rssCard.implicitHeight

                    RssWidget {
                        id: rssCard
                        anchors.fill: parent
                    }
                    onTapped: rssCard.refresh()
                }
            }
        }

        // Pixel shift: while the screen is on, nudge the content by a few px
        // every minute so a static clock face can't burn into the panel.
        Timer {
            interval: 60000
            running: backlight.screenOn
            repeat: true
            onTriggered: {
                pixelShift.x = Math.round((Math.random() - 0.5) * 8)
                pixelShift.y = Math.round((Math.random() - 0.5) * 8)
            }
        }
    }

    // Bottom menu bar (alarms, later more entries).
    BarWidget {
        id: barWidget
        objectName: "barWidget" // for tests / remote inspection
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        opacity: root.dimLevel
        onAlarmsRequested: configureWidget.open()
        onWidgetsRequested: widgetPicker.open()
    }

    // Add/remove start-page widgets (gear per row -> WidgetSettings).
    WidgetPicker {
        id: widgetPicker
        objectName: "widgetPicker"
        anchors.fill: parent
        z: 15
        onSettingsRequested: function (name) { widgetSettings.open(name) }
    }

    // Per-widget settings page (clock, weather, radio stations + search, RSS feed).
    WidgetSettings {
        id: widgetSettings
        anchors.fill: parent
        radioWidget: radioCard
        rainWidget: rainCard
        z: 16
    }

    // Saved RSS feed (settings) overrides the default/env feed URL.
    Connections {
        target: appSettings
        function onChanged() {
            root.applyRssUrl()
            root.applyVolumes()
            root.applyBrightness()
        }
    }

    // Alarm management overlay (list + add/edit form + sound file browser).
    AlarmConfigureWidget {
        id: configureWidget
        objectName: "configureWidget"
        anchors.fill: parent
        visible: false
        z: 20
    }

    // Fullscreen alarm overlay - on top of everything while ringing.
    AlarmWidget {
        id: alarmWidget
        objectName: "alarmWidget"
        anchors.fill: parent
        visible: false
        z: 40
    }

    // The first touch on a DARK screen (idle blank / night-off) only wakes it:
    // it is swallowed here, so nobody starts the radio or opens a menu by
    // tapping a button they cannot see. Sits above everything, inactive while
    // the screen is on.
    MouseArea {
        id: wakeCatcher
        objectName: "wakeCatcher"
        anchors.fill: parent
        z: 100
        property bool swallowing: false // stays true until the finger is lifted
        enabled: !backlight.screenOn || swallowing
        onPressed: { swallowing = true; backlight.poke() }
        onReleased: swallowing = false
        onCanceled: swallowing = false
    }

    //------------------------------------------------------------------------
    // Composition root wiring: alarm callback -> fullscreen AlarmWidget.
    // (The widget starts the sound via soundService and disarms the alarm on
    // close - see AlarmWidget.qml.)
    //------------------------------------------------------------------------
    Connections {
        target: alarmService
        function onAlarmTriggered(alarmId) {
            radioService.stop() // the alarm must be audible
            rainCard.stop()
            alarmWidget.trigger(alarmId)
        }
    }
    } // panel
}
