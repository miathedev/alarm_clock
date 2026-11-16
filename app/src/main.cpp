// main.cpp: Composition root: creates the services and exposes them to QML.
#include <QGuiApplication>
#include <QHash>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QString>
#include <QUrl>

#include <memory>

#include "AlarmListModel.hpp"
#include "AlarmService.hpp"
#include "AppConfig.hpp"
#include "AppSettings.hpp"
#include "BacklightService.hpp"
#include "LayoutService.hpp"
#include "RadioBrowserService.hpp"
#include "RssService.hpp"
#include "ScreenshotTrigger.hpp"
#include "SoundLibrary.hpp"
#include "SoundService.hpp"
#include "TimeService.hpp"
#include "TimeZoneService.hpp"
#include "WeatherService.hpp"

int main(int argc, char *argv[])
{
    // The UI is laid out for the fixed 480x1920 panel and scales itself in
    // Main.qml (panelScale) - user/session scale variables must not distort it.
    // Has to happen before QGuiApplication reads the environment.
    for (const char *var :
         {"QT_SCALE_FACTOR", "QT_SCREEN_SCALE_FACTORS", "QT_AUTO_SCREEN_SCALE_FACTOR",
          "QT_SCALE_FACTOR_ROUNDING_POLICY", "QT_FONT_DPI"})
        qunsetenv(var);

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("alarm-clock"));
    // Stable WM_CLASS ("alarm-clock" / "Alarm-clock" on X11, app_id
    // "alarm-clock" on Wayland) - lets the WM match the kiosk window in
    // criteria, e.g. i3: for_window [class="Alarm-clock"] floating enable.
    // Set desktopFileName only when the .desktop file is actually installed
    // (the image ships it to /usr/share/applications, on a desktop host copy
    // deploy/alarm-clock.desktop to ~/.local/share/applications) - otherwise
    // the Wayland portal logs "App info not found for 'alarm-clock.desktop'".
    // Without it WM_CLASS falls back to the app name - same class anyway.
    const QString desktopFile = QStandardPaths::locate(QStandardPaths::ApplicationsLocation,
                                                       QStringLiteral("alarm-clock.desktop"));
    if (!desktopFile.isEmpty())
        QGuiApplication::setDesktopFileName(desktopFile);
    QGuiApplication::setOrganizationName(QStringLiteral("metzler.systems"));
    QGuiApplication::setApplicationVersion(QStringLiteral(APP_VERSION));

    //------------------------------------------------------------------------
    // SERVICES (composition root - the only place that wires them together)
    //------------------------------------------------------------------------
    // Time + NTP-trust state for the QML clock face.
    TimeService timeService;

    // Panel backlight (sysfs on the Pi), night dim schedule, idle blank.
    BacklightService backlightService(AppConfig::backlightDevice(), AppConfig::idleTimeoutSec());

    // Alarms (UTC storage, alarmTriggered callback) + sound playback.
    // Separation of concerns: the two services do NOT know each other, the
    // bridge is AlarmService::alarmTriggered, connected in Main.qml to the
    // AlarmWidget (which starts/stops the sound via SoundService).
    AlarmService alarmService(AppConfig::alarmStoragePath());
    AlarmListModel alarmListModel(&alarmService);
    SoundService soundService;

    // Local<->UTC conversion + weekday names for the QML alarm widgets.
    TimeZoneService timeZone;

    // Which start-page widgets are shown + their settings (layout.json).
    LayoutService layoutService(AppConfig::layoutStoragePath());
    AppSettings appSettings(&layoutService);

    // Internet radio widget: its OWN SoundService instance, so radio and alarm
    // never stop each other (the alarm callback in Main.qml pauses the radio).
    SoundService radioService;
    radioService.setVolume(0.6f);

    // Rain sound widget: its own SoundService (never interferes with alarm or
    // radio) + the list of rain files on the device.
    SoundService rainService;
    SoundLibrary rainSounds(AppConfig::rainSoundFolders());

    // Live weather (Open-Meteo) for the weather widget, location comes from
    // the widget settings (Main.qml / WeatherWidget).
    WeatherService weatherService;

    // Internet radio directory (station search + stream URL lookup).
    RadioBrowserService radioBrowser;

    // RSS widget feed: env override > default (Tagesschau).
    RssService rssService(AppConfig::rssUrl());

    //------------------------------------------------------------------------
    // Draw context
    //------------------------------------------------------------------------
    QQmlApplicationEngine engine;
    const QHash<QString, QObject *> services = {
        {QStringLiteral("timeService"), &timeService},
        {QStringLiteral("backlight"), &backlightService},
        {QStringLiteral("alarmService"), &alarmService},
        {QStringLiteral("alarmListModel"), &alarmListModel},
        {QStringLiteral("soundService"), &soundService},
        {QStringLiteral("timeZone"), &timeZone},
        {QStringLiteral("layoutService"), &layoutService},
        {QStringLiteral("appSettings"), &appSettings},
        {QStringLiteral("radioService"), &radioService},
        {QStringLiteral("rssService"), &rssService},
        {QStringLiteral("rainService"), &rainService},
        {QStringLiteral("rainSounds"), &rainSounds},
        {QStringLiteral("radioBrowser"), &radioBrowser},
        {QStringLiteral("weatherService"), &weatherService},
    };
    for (auto it = services.constBegin(); it != services.constEnd(); ++it)
        engine.rootContext()->setContextProperty(it.key(), it.value());
    engine.rootContext()->setContextProperty(QStringLiteral("defaultSoundFolder"),
                                             AppConfig::soundFolder());
    engine.load(QUrl(QStringLiteral("qrc:/AlarmClock/qml/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;

    // Debug aid: only active when ALARMCLOCK_SHOT_DIR is set (see ScreenshotTrigger).
    std::unique_ptr<ScreenshotTrigger> screenshots;
    const QString shotDir = qEnvironmentVariable("ALARMCLOCK_SHOT_DIR");
    if (!shotDir.isEmpty()) {
        if (auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().first()))
            screenshots = std::make_unique<ScreenshotTrigger>(win, shotDir);
    }

    return app.exec();
}
