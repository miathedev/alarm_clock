// QmlTestSupport.hpp: shared helpers for the offscreen QML tests (fixture, error capture,
// screenshots).
#pragma once

#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QUrl>
#include <QtTest>

#include <memory>

#include "AlarmListModel.hpp"
#include "AlarmService.hpp"
#include "AppSettings.hpp"
#include "BacklightService.hpp"
#include "LayoutService.hpp"
#include "RadioBrowserService.hpp"
#include "RssService.hpp"
#include "SoundLibrary.hpp"
#include "SoundService.hpp"
#include "TimeService.hpp"
#include "TimeZoneHelper.hpp"
#include "TimeZoneService.hpp"
#include "WeatherService.hpp"

namespace QmlTest
{
// QML runtime errors (ReferenceError/TypeError/...) captured for assertions.
inline QStringList g_errors;
inline QtMessageHandler g_oldHandler = nullptr;

inline void errorHandler(QtMsgType, const QMessageLogContext &, const QString &msg)
{
    if (qEnvironmentVariableIsSet("DUMP_ALL"))
        fprintf(stderr, "QMLMSG: %s\n", qPrintable(msg));
    if (msg.contains(QStringLiteral("ReferenceError")) ||
        msg.contains(QStringLiteral("TypeError")) ||
        msg.contains(QStringLiteral("is not defined")) ||
        msg.contains(QStringLiteral("was not initialized")) ||
        msg.contains(QStringLiteral("Cannot create delegate")) ||
        msg.contains(QStringLiteral("Error:")))
        g_errors.append(msg);
}

/// Call from initTestCase() / cleanupTestCase().
inline void installErrorHandler()
{
    g_errors.clear();
    g_oldHandler = qInstallMessageHandler(errorHandler);
}
inline void removeErrorHandler()
{
    qInstallMessageHandler(g_oldHandler);
}

/**
 * The whole app as the tests need it: temp storage, the real services and the
 * engine with Main.qml, wired like main.cpp does. Members are destroyed in
 * reverse order, so the engine always dies before the services it uses.
 *
 * Configure services first (e.g. layout.setWidgetVisible), then load().
 */
struct AppFixture
{
    QTemporaryDir dir;
    AlarmService alarms;
    AlarmListModel alarmModel{&alarms};
    TimeService timeService;
    BacklightService backlight;
    SoundService sound;
    TimeZoneService tz;
    LayoutService layout;
    AppSettings appSettings{&layout};
    std::unique_ptr<QQmlApplicationEngine> engine;

    /// `layoutPath` empty = own layout.json in the temp dir, else reuse that file
    /// (simulates a restart of the app with the stored layout).
    explicit AppFixture(const QString &layoutPath = QString())
        : alarms(dir.filePath(QStringLiteral("alarms.json"))),
          layout(layoutPath.isEmpty() ? dir.filePath(QStringLiteral("layout.json")) : layoutPath)
    {
        g_errors.clear();
    }

    /// Loads Main.qml (same context properties as main.cpp) and returns the root window.
    QObject *load()
    {
        engine = std::make_unique<QQmlApplicationEngine>();
        QQmlContext *ctx = engine->rootContext();
        ctx->setContextProperty(QStringLiteral("timeService"), &timeService);
        ctx->setContextProperty(QStringLiteral("backlight"), &backlight);
        ctx->setContextProperty(QStringLiteral("alarmService"), &alarms);
        ctx->setContextProperty(QStringLiteral("alarmListModel"), &alarmModel);
        ctx->setContextProperty(QStringLiteral("soundService"), &sound);
        ctx->setContextProperty(QStringLiteral("timeZone"), &tz);
        ctx->setContextProperty(QStringLiteral("layoutService"), &layout);
        ctx->setContextProperty(QStringLiteral("appSettings"), &appSettings);
        // Engine-owned extras (empty feed URL and port 1 = no real network).
        const QUrl nowhere(QStringLiteral("http://127.0.0.1:1"));
        ctx->setContextProperty(QStringLiteral("radioService"), new SoundService(engine.get()));
        ctx->setContextProperty(QStringLiteral("rssService"), new RssService(QUrl(), engine.get()));
        ctx->setContextProperty(QStringLiteral("rainService"), new SoundService(engine.get()));
        ctx->setContextProperty(QStringLiteral("rainSounds"),
                                new SoundLibrary({QStringLiteral(RAIN_TEST_DIR)}, engine.get()));
        ctx->setContextProperty(QStringLiteral("weatherService"),
                                new WeatherService(nowhere, nowhere, engine.get()));
        ctx->setContextProperty(QStringLiteral("radioBrowser"),
                                new RadioBrowserService(nowhere, engine.get()));
        ctx->setContextProperty(QStringLiteral("defaultSoundFolder"), QStringLiteral("/tmp"));
        engine->load(QUrl(QStringLiteral("qrc:/AlarmClock/qml/Main.qml")));
        return engine->rootObjects().value(0);
    }

    /// With DUMP_UI=<prefix> in the environment: save the window to <prefix>-<name>.png.
    void dumpUi(const QString &name, int waitMs = 300) const
    {
        if (!qEnvironmentVariableIsSet("DUMP_UI") || !engine || engine->rootObjects().isEmpty())
            return;
        QTest::qWait(waitMs); // let the delegates polish before grabbing
        if (auto *win = qobject_cast<QQuickWindow *>(engine->rootObjects().first()))
            win->grabWindow().save(qEnvironmentVariable("DUMP_UI") + QLatin1Char('-') + name +
                                   QStringLiteral(".png"));
    }
};
} // namespace QmlTest

/// Fails the test when the QML engine logged a runtime error.
#define VERIFY_NO_QML_ERRORS()                                                                     \
    QVERIFY2(QmlTest::g_errors.isEmpty(), qPrintable(QmlTest::g_errors.join(QLatin1Char('\n'))))
