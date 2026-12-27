// tst_QmlSettings.cpp: Offscreen tests of volume, brightness, rain and sleep (settings applied to
// the services).
#include "QmlTestSupport.hpp"

// Force the offscreen QPA platform before QGuiApplication is constructed
// (static init runs before main()).
namespace
{
struct OffscreenEnv
{
    OffscreenEnv() { qputenv("QT_QPA_PLATFORM", "offscreen"); }
};
OffscreenEnv offscreenEnv;

QPointingDevice *touchDevice()
{
    static QPointingDevice *device = QTest::createTouchDevice();
    return device;
}
} // namespace

/**
 * Offscreen tests of volume, brightness, rain and sleep (settings applied to the services).
 * All QML runtime errors are captured (see QmlTestSupport.hpp) and asserted empty.
 * Screenshots: DUMP_UI=/tmp/ui writes /tmp/ui-<name>.png.
 */
class TestQmlSettings : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QmlTest::installErrorHandler(); }
    void cleanupTestCase() { QmlTest::removeErrorHandler(); }
    void volumeSettingsApply();
    void brightnessSettingsApply();
    void rainWidgetWorks();
    void rainSettingsPageOpens();
    void firstTouchOnDarkScreenOnlyWakes();
    void sleepWidgetTurnsScreenOff();
    void touchOnButtonKeepsScreenAwake();
};

/**
 * Volume settings: the "volume" row of the picker opens its settings page, the
 * stored slider values (perceived loudness v) become the linear gain v^2 of the
 * alarm / radio SoundService, also right at startup. The alarm preview only
 * stops what it started.
 */
void TestQmlSettings::volumeSettingsApply()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());
    app.layout.setWidgetSetting(QStringLiteral("volume"), QStringLiteral("alarm"), 0.5);

    QObject *root = app.load();
    QVERIFY(root);
    auto *radio = qvariant_cast<SoundService *>(
        app.engine->rootContext()->contextProperty(QStringLiteral("radioService")));
    QVERIFY(radio);

    // Applied at startup (saved 0.5 -> gain 0.25, radio default 0.8 -> 0.64).
    QVERIFY(qFuzzyCompare(app.sound.volume(), 0.25f));
    QVERIFY(qFuzzyCompare(radio->volume(), 0.64f));

    // Live changes.
    app.layout.setWidgetSetting(QStringLiteral("volume"), QStringLiteral("alarm"), 1.0);
    app.layout.setWidgetSetting(QStringLiteral("volume"), QStringLiteral("radio"), 0.5);
    QVERIFY(qFuzzyCompare(app.sound.volume(), 1.0f));
    QVERIFY(qFuzzyCompare(radio->volume(), 0.25f));

    // The picker row opens the page, the preview toggles and stops on close.
    QObject *picker = root->findChild<QObject *>(QStringLiteral("widgetPicker"));
    QObject *settings = root->findChild<QObject *>(QStringLiteral("widgetSettings"));
    QVERIFY(picker && settings);
    QVERIFY(QMetaObject::invokeMethod(picker, "settingsRequested", Qt::DirectConnection,
                                      Q_ARG(QString, QStringLiteral("volume"))));
    QCOMPARE(settings->property("visible").toBool(), true);
    QCOMPARE(settings->property("widgetName").toString(), QStringLiteral("volume"));
    QVERIFY(QMetaObject::invokeMethod(settings, "startPreview"));
    QCOMPARE(settings->property("previewing").toBool(), true);

    app.dumpUi(QStringLiteral("volume"));

    QVERIFY(QMetaObject::invokeMethod(settings, "close"));
    QCOMPARE(settings->property("previewing").toBool(), false);
    VERIFY_NO_QML_ERRORS();
}

/**
 * Brightness settings: "auto" (default) follows the schedule, switching to
 * manual maps the slider 0..1 to 5..100 % and overrides it, also at startup.
 */
void TestQmlSettings::brightnessSettingsApply()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());
    app.layout.setWidgetSetting(QStringLiteral("brightness"), QStringLiteral("auto"), false);
    app.layout.setWidgetSetting(QStringLiteral("brightness"), QStringLiteral("level"), 0.0);

    QObject *root = app.load();
    QVERIFY(root);

    QCOMPARE(app.backlight.manualPercent(), 1); // slider at 0 -> floor of 1 %
    QCOMPARE(app.backlight.percent(), 1);

    app.layout.setWidgetSetting(QStringLiteral("brightness"), QStringLiteral("level"), 1.0);
    QCOMPARE(app.backlight.percent(), 100);

    app.layout.setWidgetSetting(QStringLiteral("brightness"), QStringLiteral("auto"), true);
    QCOMPARE(app.backlight.manualPercent(), -1);

    // Schedule values from the settings: defaults dim to ~20 % from 20:00 to 07:00,
    // all four are adjustable.
    QCOMPARE(app.backlight.dayPercent(), 100);
    QCOMPARE(app.backlight.nightPercent(), 20);
    QCOMPARE(app.backlight.nightStartMinute(), 20 * 60);
    QCOMPARE(app.backlight.nightEndMinute(), 7 * 60);
    app.layout.setWidgetSetting(QStringLiteral("brightness"), QStringLiteral("dayLevel"), 0.5);
    app.layout.setWidgetSetting(QStringLiteral("brightness"), QStringLiteral("nightLevel"), 0.0);
    app.layout.setWidgetSetting(QStringLiteral("brightness"), QStringLiteral("nightStart"),
                                21 * 60 + 15);
    app.layout.setWidgetSetting(QStringLiteral("brightness"), QStringLiteral("nightEnd"),
                                6 * 60 + 30);
    QCOMPARE(app.backlight.dayPercent(), 51); // 1 + 99 * 0.5, rounded
    QCOMPARE(app.backlight.nightPercent(), 1);
    QCOMPARE(app.backlight.nightStartMinute(), 21 * 60 + 15);
    QCOMPARE(app.backlight.nightEndMinute(), 6 * 60 + 30);
    QCOMPARE(app.backlight.nightOff(), false);
    app.layout.setWidgetSetting(QStringLiteral("brightness"), QStringLiteral("nightOff"), true);
    QCOMPARE(app.backlight.nightOff(), true);

    QObject *picker = root->findChild<QObject *>(QStringLiteral("widgetPicker"));
    QObject *settings = root->findChild<QObject *>(QStringLiteral("widgetSettings"));
    QVERIFY(picker && settings);
    QVERIFY(QMetaObject::invokeMethod(picker, "settingsRequested", Qt::DirectConnection,
                                      Q_ARG(QString, QStringLiteral("brightness"))));
    QCOMPARE(settings->property("visible").toBool(), true);
    app.dumpUi(QStringLiteral("brightness"));
    VERIFY_NO_QML_ERRORS();
}

/**
 * A touch on a button (a MouseArea above the full-screen touch catcher) must
 * still count as activity: after 1.6 s + 1.6 s with an idle timeout of 3 s the
 * screen is only awake if the touch in between reset the idle timer (the
 * margins are wide, a loaded CI or dev machine delays qWait).
 */
void TestQmlSettings::touchOnButtonKeepsScreenAwake()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());
    app.layout.setWidgetVisible(QStringLiteral("rain"), true);
    app.backlight.setIdleTimeoutSec(3);

    auto *win = qobject_cast<QQuickWindow *>(app.load());
    QVERIFY(win);
    win->show();
    QVERIFY(QTest::qWaitForWindowExposed(win));
    app.backlight.poke(); // idle clock starts now, not at setIdleTimeoutSec
    // The button row is made of Repeater delegates (not findable): hit the stop button
    // = third of four, 40 px above the card bottom.
    auto *rain = win->findChild<QQuickItem *>(QStringLiteral("rainWidget"));
    QVERIFY(rain);
    const QPoint where =
        rain->mapToScene(QPointF(rain->width() * 0.62, rain->height() - 24 - 40)).toPoint();

    QTest::qWait(1600);
    QVERIFY(app.backlight.screenOn());
    QTest::QTouchEventSequence touch = QTest::touchEvent(win, touchDevice());
    touch.press(0, where, win).commit();
    touch.release(0, where, win).commit();
    QTest::qWait(1600);
    QVERIFY2(app.backlight.screenOn(), "the touch did not reset the idle timer");
    app.backlight.setIdleTimeoutSec(0);
    VERIFY_NO_QML_ERRORS();
}

/**
 * The rain widget has its own settings page (sound list and duration chips),
 * it must open without QML errors and list the bundled sounds.
 */
void TestQmlSettings::rainSettingsPageOpens()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());
    app.layout.setWidgetVisible(QStringLiteral("rain"), true);

    QObject *root = app.load();
    QVERIFY(root);
    QObject *picker = root->findChild<QObject *>(QStringLiteral("widgetPicker"));
    QObject *settings = root->findChild<QObject *>(QStringLiteral("widgetSettings"));
    QVERIFY(picker && settings);
    QVERIFY(QMetaObject::invokeMethod(picker, "settingsRequested", Qt::DirectConnection,
                                      Q_ARG(QString, QStringLiteral("rain"))));
    QCOMPARE(settings->property("visible").toBool(), true);
    QTest::qWait(100);
    app.dumpUi(QStringLiteral("settings-rain"));
    VERIFY_NO_QML_ERRORS();
}

/**
 * Rain widget: lists the bundled sounds, START begins a countdown of the
 * configured duration, STOP / alarm end it, selecting another sound is saved.
 */
void TestQmlSettings::rainWidgetWorks()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());
    app.layout.setWidgetVisible(QStringLiteral("rain"), true);

    QObject *root = app.load();
    QVERIFY(root);
    QObject *rain = root->findChild<QObject *>(QStringLiteral("rainWidget"));
    QObject *w = root->findChild<QObject *>(QStringLiteral("widget-rain"));
    QVERIFY(rain && w);
    QCOMPARE(w->property("visible").toBool(), true);
    if (qEnvironmentVariableIsSet("DUMP_UI")) {
        app.dumpUi(QStringLiteral("rain"));
    }

    const QVariantList sounds = rain->property("sounds").toList();
    QVERIFY2(sounds.size() >= 2, "sounds/rain should ship at least two files");
    QCOMPARE(rain->property("minutes").toInt(), 60); // default: one hour
    QCOMPARE(rain->property("running").toBool(), false);

    QVERIFY(QMetaObject::invokeMethod(rain, "start"));
    QCOMPARE(rain->property("running").toBool(), true);
    QCOMPARE(rain->property("remaining").toInt(), 3600);

    // Another duration applies to the next start.
    QVERIFY(QMetaObject::invokeMethod(rain, "stop"));
    QCOMPARE(rain->property("running").toBool(), false);
    app.layout.setWidgetSetting(QStringLiteral("rain"), QStringLiteral("minutes"), 30);
    QCOMPARE(rain->property("minutes").toInt(), 30);
    QVERIFY(QMetaObject::invokeMethod(rain, "start"));
    QCOMPARE(rain->property("remaining").toInt(), 1800);

    // Next sound is persisted by file name (wraps around at the end).
    const int before = rain->property("soundIndex").toInt();
    QVERIFY(QMetaObject::invokeMethod(rain, "step", Q_ARG(QVariant, 1)));
    QTRY_COMPARE(rain->property("soundIndex").toInt(), (before + 1) % sounds.size());
    QCOMPARE(
        app.layout.widgetSetting(QStringLiteral("rain"), QStringLiteral("sound")).toString(),
        sounds.at((before + 1) % sounds.size()).toMap().value(QStringLiteral("file")).toString());
    QTRY_COMPARE(rain->property("remaining").toInt(), 1800); // restarted, full duration

    // A ringing alarm ends the rain.
    QCOMPARE(rain->property("running").toBool(), true);
    QVERIFY(QMetaObject::invokeMethod(&app.alarms, "alarmTriggered", Qt::DirectConnection,
                                      Q_ARG(quint64, 999))); // unknown id: only the wiring runs
    QCOMPARE(rain->property("running").toBool(), false);

    VERIFY_NO_QML_ERRORS();
}

/**
 * Night-stand safety: when the screen is dark (idle blank), the first touch only
 * wakes it and does NOT press the button underneath, the next touch works.
 */
void TestQmlSettings::firstTouchOnDarkScreenOnlyWakes()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());
    app.backlight.setIdleTimeoutSec(1);

    auto *win = qobject_cast<QQuickWindow *>(app.load());
    QVERIFY(win);
    win->show();
    QVERIFY(QTest::qWaitForWindowExposed(win));
    // The bar's buttons are Repeater delegates (not findable): click the right
    // half of the bar = the "Settings" button.
    auto *bar = win->findChild<QQuickItem *>(QStringLiteral("barWidget"));
    QObject *picker = win->findChild<QObject *>(QStringLiteral("widgetPicker"));
    QVERIFY(bar && picker);
    const QPoint where = bar->mapToScene(QPointF(bar->width() * 0.75, bar->height() / 2)).toPoint();

    QTRY_VERIFY_WITH_TIMEOUT(!app.backlight.screenOn(), 6000); // idle blank after 1 s
    QTest::mouseClick(win, Qt::LeftButton, Qt::NoModifier, where);
    QVERIFY(app.backlight.screenOn());                     // woke up ...
    QCOMPARE(picker->property("visible").toBool(), false); // ... but pressed nothing

    app.backlight.setIdleTimeoutSec(0); // stay awake
    QTest::mouseClick(win, Qt::LeftButton, Qt::NoModifier, where);
    QCOMPARE(picker->property("visible").toBool(), true); // normal touch works again

    VERIFY_NO_QML_ERRORS();
}

/**
 * Sleep widget: its button turns the screen off at once (sound is not touched),
 * the next touch only wakes it.
 */
void TestQmlSettings::sleepWidgetTurnsScreenOff()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());
    app.layout.setWidgetVisible(QStringLiteral("clock"), false); // sleep card near the top
    app.layout.setWidgetVisible(QStringLiteral("weather"), false);
    app.layout.setWidgetVisible(QStringLiteral("sleep"), true);

    auto *win = qobject_cast<QQuickWindow *>(app.load());
    QVERIFY(win);
    win->show();
    QVERIFY(QTest::qWaitForWindowExposed(win));
    auto *button = win->findChild<QQuickItem *>(QStringLiteral("sleepButton"));
    QVERIFY(button);
    const QPoint where =
        button->mapToScene(QPointF(button->width() / 2, button->height() / 2)).toPoint();

    QVERIFY(app.backlight.screenOn());
    QTest::mouseClick(win, Qt::LeftButton, Qt::NoModifier, where);
    QVERIFY(!app.backlight.screenOn());
    QCOMPARE(app.backlight.dimLevel(), 0.0);

    QTest::mouseClick(win, Qt::LeftButton, Qt::NoModifier, where); // wakes, press swallowed
    QVERIFY(app.backlight.screenOn());

    VERIFY_NO_QML_ERRORS();
}

QTEST_MAIN(TestQmlSettings)
#include "tst_QmlSettings.moc"
