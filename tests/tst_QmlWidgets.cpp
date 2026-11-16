// tst_QmlWidgets.cpp: Offscreen tests of the start page: widget layout, picker, settings pages,
// keyboard.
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
} // namespace

/**
 * Offscreen tests of the start page: widget layout, picker, settings pages, keyboard.
 * All QML runtime errors are captured (see QmlTestSupport.hpp) and asserted empty.
 * Screenshots: DUMP_UI=/tmp/ui writes /tmp/ui-<name>.png.
 */
class TestQmlWidgets : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QmlTest::installErrorHandler(); }
    void cleanupTestCase() { QmlTest::removeErrorHandler(); }
    void widgetsLoad();
    void windowGeometry();
    void onScreenKeyboardWorks();
    void weatherWidgetWorks();
    void widgetsFlow();
    void widgetSettingsWork();
    void widgetPickerTogglesWidgets();
};

void TestQmlWidgets::widgetsLoad()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());

    QObject *root = app.load();
    QVERIFY(root);

    QObject *bar = root->findChild<QObject *>(QStringLiteral("barWidget"));
    QObject *configure = root->findChild<QObject *>(QStringLiteral("configureWidget"));
    QObject *alarmW = root->findChild<QObject *>(QStringLiteral("alarmWidget"));
    QVERIFY(bar && configure && alarmW);
    QCOMPARE(alarmW->property("visible").toBool(), false);
    QCOMPARE(configure->property("visible").toBool(), false);

    // BarWidget signal path: alarmsRequested -> Main.qml opens the configure widget.
    // (Signals are invokable methods - invoking emits them.)
    QVERIFY(QMetaObject::invokeMethod(bar, "alarmsRequested", Qt::DirectConnection));
    QCOMPARE(configure->property("visible").toBool(), true);

    // Configure widget lists alarms through the service (QML model refresh).
    app.alarms.addAlarmUtcDays(0x15, QTime(7, 30), QStringLiteral("Sport"), // Mon, Wed, Fri
                               QStringLiteral("qrc:/sounds/alarm.wav"));
    QObject *alarmList = root->findChild<QObject *>(QStringLiteral("alarmList"));
    QVERIFY(alarmList);
    QCOMPARE(alarmList->property("count").toInt(), 1); // ListView got the model

    QVERIFY(QMetaObject::invokeMethod(configure, "close"));
    QCOMPARE(configure->property("visible").toBool(), false);

    // Visual review helper: DUMP_UI=/tmp/ui saves screenshots of both screens.
    app.dumpUi(QStringLiteral("main"), 500);
    QMetaObject::invokeMethod(configure, "open");
    app.dumpUi(QStringLiteral("configure"));
    QMetaObject::invokeMethod(configure, "close");

    VERIFY_NO_QML_ERRORS();
}

/**
 * The root window must be hard-bound to the panel resolution and "floating"
 * on the desktop: 480 x 1920 with minimum == maximum (not resizable) and
 * frameless + always-on-top flags. On the Pi (EGLFS) visibility is FullScreen
 * and the image pins the DSI mode to 480x1920 (see image/stage-clock).
 */
void TestQmlWidgets::windowGeometry()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());

    QObject *root = app.load();
    QVERIFY(root);

    QCOMPARE(root->property("width").toInt(), 480);
    QCOMPARE(root->property("height").toInt(), 1920);
    QCOMPARE(root->property("minimumWidth").toInt(), 480);
    QCOMPARE(root->property("maximumWidth").toInt(), 480);
    QCOMPARE(root->property("minimumHeight").toInt(), 1920);
    QCOMPARE(root->property("maximumHeight").toInt(), 1920);

    const auto flags = root->property("flags").value<Qt::WindowFlags>();
    QVERIFY(flags & Qt::FramelessWindowHint);
    QVERIFY(flags & Qt::WindowStaysOnTopHint);

    // i3 auto-floats UTILITY/DIALOG/SPLASH/transient windows (i3 manage.c) -
    // on X11 the app must therefore use Qt.Tool (= _NET_WM_WINDOW_TYPE_UTILITY,
    // mapped by Qt's xcb platform), so it spawns floating WITHOUT user config.
    // (Offscreen here -> plain Qt.Window type, the xcb branch is tested via
    // the invokable windowFlagsFor().)
    QVariant retXcb, retOff;
    QVERIFY(QMetaObject::invokeMethod(root, "windowFlagsFor", Q_RETURN_ARG(QVariant, retXcb),
                                      Q_ARG(QVariant, QVariant(QStringLiteral("xcb")))));
    QCOMPARE(retXcb.toInt() & int(Qt::WindowType_Mask), int(Qt::Tool));
    QVERIFY(retXcb.toInt() & int(Qt::FramelessWindowHint));
    QVERIFY(retXcb.toInt() & int(Qt::WindowStaysOnTopHint));
    QVERIFY(QMetaObject::invokeMethod(root, "windowFlagsFor", Q_RETURN_ARG(QVariant, retOff),
                                      Q_ARG(QVariant, QVariant(QStringLiteral("offscreen")))));
    QCOMPARE(retOff.toInt() & int(Qt::WindowType_Mask), int(Qt::Window));
    QVERIFY(!(retOff.toInt() & int(Qt::WindowType_Mask) & ~int(Qt::Window)));

    // fittedSize: on a desktop WM the window is the panel size 480x1920 when
    // the screen can show it, otherwise scaled down to fit (aspect 1:4 kept).
    // kiosk/headless platforms always get the exact panel size (so a smaller
    // screen never makes the fixed-size window overflow / cover the screen).
    auto fitted = [&](const char *platform, int availW, int availH, qreal dpr, int expectW,
                      int expectH) {
        QVariant ret;
        QVERIFY(QMetaObject::invokeMethod(
            root, "fittedSize", Q_RETURN_ARG(QVariant, ret),
            Q_ARG(QVariant, QVariant(QString(QLatin1String(platform)))),
            Q_ARG(QVariant, QVariant(availW)), Q_ARG(QVariant, QVariant(availH)),
            Q_ARG(QVariant, QVariant(dpr))));
        const QVariantMap m = ret.toMap();
        QCOMPARE(m.value(QStringLiteral("w")).toInt(), expectW);
        QCOMPARE(m.value(QStringLiteral("h")).toInt(), expectH);
    };
    // Desktop: the window shows the panel at its PHYSICAL size 480x1920
    // (logical = 480/dpr x 1920/dpr) when that fits the screen, else it is
    // scaled down to fit (aspect 1:4 kept).
    fitted("xcb", 1920, 1080, 2, 240, 960);       // 4K@2x (logical 1920x1080) -> 480x1920 physical
    fitted("xcb", 1920, 1080, 1, 270, 1080);      // 1080p@1x -> panel doesn't fit -> fit to screen
    fitted("xcb", 2160, 3840, 1, 480, 1920);      // big screen @1x -> exact panel size
    fitted("wayland", 1080, 1920, 1, 480, 1920);  // portrait screen @1x -> exact
    fitted("eglfs", 480, 1920, 1, 480, 1920);     // kiosk: fullscreen anyway -> exact logical
    fitted("offscreen", 1024, 768, 1, 480, 1920); // headless test -> exact (test asserts 480x1920)

    // Same values on the actual QWindow (what the WM sees).
    auto *win = qobject_cast<QQuickWindow *>(root);
    QVERIFY(win);
    QCOMPARE(win->width(), 480);
    QCOMPARE(win->height(), 1920);
    QVERIFY(win->flags() & Qt::FramelessWindowHint);
    QVERIFY(win->flags() & Qt::WindowStaysOnTopHint);

    VERIFY_NO_QML_ERRORS();
}

/**
 * On-screen keyboard (touch input for the label field - EGLFS has no input
 * method): tapping the label field opens it, keys append at the cursor,
 * shift is one-shot, backspace deletes before the cursor, the symbols layer
 * carries umlauts/digits, return closes it again. Drives both the public
 * functions and one real key item (tap()).
 */
void TestQmlWidgets::onScreenKeyboardWorks()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());

    QObject *root = app.load();
    QVERIFY(root);

    QObject *configure = root->findChild<QObject *>(QStringLiteral("configureWidget"));
    QVERIFY(configure);
    QVERIFY(QMetaObject::invokeMethod(configure, "open"));

    QObject *osk = root->findChild<QObject *>(QStringLiteral("onScreenKeyboard"));
    QVERIFY(osk);
    QCOMPARE(osk->property("visible").toBool(), false);
    QObject *labelInput = root->findChild<QObject *>(QStringLiteral("labelInput"));
    QVERIFY(labelInput);
    QCOMPARE(labelInput->property("text").toString(), QString());

    // Tap the label field -> keyboard opens, field has focus.
    QVERIFY(QMetaObject::invokeMethod(configure, "focusLabel"));
    QCOMPARE(osk->property("visible").toBool(), true);
    QCOMPARE(labelInput->property("activeFocus").toBool(), true);

    // Type "Sport" through the public pressKey API (same path the keys use).
    const QString word = QStringLiteral("Sport");
    for (const QChar c : word) {
        QVERIFY(QMetaObject::invokeMethod(osk, "pressKey", Q_ARG(QVariant, QVariant(QString(c)))));
    }
    QCOMPARE(labelInput->property("text").toString(), word);
    QCOMPARE(configure->property("selLabel").toString(), word); // synced via onTextChanged

    // Real key item path: tap key (row 0, col 0) = "q" -> appended at cursor.
    // (Repeater items are visual children, not QObject children - so search
    // via childItems(), not findChild().)
    auto *oskItem = qobject_cast<QQuickItem *>(osk);
    QVERIFY(oskItem);
    std::function<QQuickItem *(QQuickItem *, const QString &)> findItem =
        [&](QQuickItem *parent, const QString &name) -> QQuickItem * {
        if (parent->objectName() == name)
            return parent;
        for (QQuickItem *c : parent->childItems()) {
            if (auto *hit = findItem(c, name))
                return hit;
        }
        return nullptr;
    };
    QQuickItem *key00 = findItem(oskItem, QStringLiteral("osk-key-0-0"));
    QVERIFY(key00);
    QVERIFY(QMetaObject::invokeMethod(key00, "tap"));
    QCOMPARE(labelInput->property("text").toString(), word + QStringLiteral("q"));

    // Shift is one-shot: one uppercase letter, then automatically back.
    QVERIFY(QMetaObject::invokeMethod(osk, "toggleShift"));
    QCOMPARE(osk->property("shift").toBool(), true);
    QVERIFY(
        QMetaObject::invokeMethod(osk, "pressKey", Q_ARG(QVariant, QVariant(QStringLiteral("p")))));
    QCOMPARE(labelInput->property("text").toString(), word + QStringLiteral("qP"));
    QCOMPARE(osk->property("shift").toBool(), false);

    // Backspace deletes the char before the cursor.
    QVERIFY(QMetaObject::invokeMethod(osk, "pressBackspace"));
    QCOMPARE(labelInput->property("text").toString(), word + QStringLiteral("q"));

    // Symbols layer: umlauts + digits.
    QVERIFY(QMetaObject::invokeMethod(osk, "toggleLayer"));
    QCOMPARE(osk->property("keyLayer").toString(), QStringLiteral("symbols"));
    QVERIFY(
        QMetaObject::invokeMethod(osk, "pressKey", Q_ARG(QVariant, QVariant(QStringLiteral("ü")))));
    QVERIFY(
        QMetaObject::invokeMethod(osk, "pressKey", Q_ARG(QVariant, QVariant(QStringLiteral("1")))));
    QCOMPARE(labelInput->property("text").toString(), word + QStringLiteral("qü1"));
    QVERIFY(QMetaObject::invokeMethod(osk, "toggleLayer"));
    QCOMPARE(osk->property("keyLayer").toString(), QStringLiteral("letters"));

    // Return closes the keyboard, the toggle button shows/hides it too.
    QVERIFY(QMetaObject::invokeMethod(osk, "pressReturn"));
    QCOMPARE(osk->property("visible").toBool(), false);
    QVERIFY(QMetaObject::invokeMethod(configure, "toggleKeyboard"));
    QCOMPARE(osk->property("visible").toBool(), true);
    QVERIFY(QMetaObject::invokeMethod(configure, "toggleKeyboard"));
    QCOMPARE(osk->property("visible").toBool(), false);

    // Visual review helper (offscreen): DUMP_UI=/tmp/ui saves a screenshot
    // with the keyboard open.
    if (qEnvironmentVariableIsSet("DUMP_UI")) {
        QVERIFY(QMetaObject::invokeMethod(configure, "focusLabel"));
        QTest::qWait(300);
        app.dumpUi(QStringLiteral("keyboard"), 0);
    }

    VERIFY_NO_QML_ERRORS();
}

/**
 * Fake weather card on the start page: present, visible, demo defaults
 * applied on completion, 4-day forecast rendered, and tapping (via
 * nextCondition()) cycles through the demo conditions.
 */
void TestQmlWidgets::weatherWidgetWorks()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());

    QObject *root = app.load();
    QVERIFY(root);

    // The cycling/icon checks below are about demo mode (live is the default).
    app.layout.setWidgetSetting(QStringLiteral("weather"), QStringLiteral("demo"), true);
    QObject *weather = root->findChild<QObject *>(QStringLiteral("weatherWidget"));
    QVERIFY(weather);
    QCOMPARE(weather->property("visible").toBool(), true);
    QCOMPARE(weather->property("conditionIndex").toInt(), 0);
    QCOMPARE(weather->property("temperature").toInt(), 21);
    QCOMPARE(weather->property("conditionText").toString(), QStringLiteral("Sunny"));

    QObject *repeater = root->findChild<QObject *>(QStringLiteral("forecastRepeater"));
    QVERIFY(repeater);
    QCOMPARE(repeater->property("count").toInt(), 4);
    QCOMPARE(weather->property("forecast").toList().size(), 4);

    // Tap-to-cycle: next demo condition changes icon + values.
    const QString firstIcon = weather->property("conditionIcon").toString();
    QVERIFY(QMetaObject::invokeMethod(weather, "nextCondition"));
    QCOMPARE(weather->property("conditionIndex").toInt(), 1);
    QCOMPARE(weather->property("temperature").toInt(), 14);
    QVERIFY(weather->property("conditionIcon").toString() != firstIcon);

    // Full cycle wraps back to the first condition.
    const int n = weather->property("demoConditions").toList().size();
    QVERIFY(n > 1);
    for (int i = 1; i < n; ++i)
        QVERIFY(QMetaObject::invokeMethod(weather, "nextCondition"));
    QCOMPARE(weather->property("conditionIndex").toInt(), 0);
    QCOMPARE(weather->property("temperature").toInt(), 21);

    // Visual review helper (offscreen): DUMP_UI=/tmp/ui saves a screenshot of
    // the widest demo condition ("Snow", -2 deg / "Feels like -6 deg") to check that
    // temperature + meta row stay inside the card.
    if (qEnvironmentVariableIsSet("DUMP_UI")) {
        for (int i = 0; i < 4; ++i)
            QVERIFY(QMetaObject::invokeMethod(weather, "nextCondition"));
        QCOMPARE(weather->property("conditionIndex").toInt(), 4);
        QCOMPARE(weather->property("temperature").toInt(), -2);
        QTest::qWait(300);
        app.dumpUi(QStringLiteral("weather-schnee"), 0);
    }

    VERIFY_NO_QML_ERRORS();
}

/**
 * Flowing start-page layout: the visible widgets are stacked top-to-bottom
 * without overlap and inside the panel width, hiding/showing a widget reflows
 * the others, and the choice survives a "restart".
 */
void TestQmlWidgets::widgetsFlow()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());
    const QString layoutPath = app.dir.filePath(QStringLiteral("layout.json"));

    QObject *root = app.load();
    QVERIFY(root);

    auto widget = [&](const char *name) {
        return root->findChild<QQuickItem *>(QStringLiteral("widget-") + QLatin1String(name));
    };
    // Items mapped into panel coordinates: { top, bottom, left, right }.
    auto rect = [&](QQuickItem *w) {
        return w->mapRectToScene(QRectF(0, 0, w->width(), w->height()));
    };

    QQuickItem *clockW = widget("clock");
    QQuickItem *weatherW = widget("weather");
    QQuickItem *radioW = widget("radio");
    QQuickItem *rssW = widget("rss");
    QVERIFY(clockW && weatherW && radioW && rssW);

    // Defaults: clock + weather shown, stacked without overlap.
    QVERIFY(clockW->isVisible() && weatherW->isVisible());
    QVERIFY(!radioW->isVisible() && !rssW->isVisible());
    QVERIFY(rect(clockW).bottom() <= rect(weatherW).top());

    // Show everything: still in order, no overlap, inside the panel width.
    app.layout.setWidgetVisible(QStringLiteral("radio"), true);
    app.layout.setWidgetVisible(QStringLiteral("rss"), true);
    QTest::qWait(50);
    const QList<QQuickItem *> order = {clockW, weatherW, radioW, rssW};
    for (int i = 0; i < order.size(); ++i) {
        const QRectF r = rect(order[i]);
        QVERIFY2(r.left() >= 0 && r.right() <= 480, "widget wider than the panel");
        QCOMPARE(r.width(), 448.0);
        if (i > 0)
            QVERIFY2(rect(order[i - 1]).bottom() <= r.top(), "widgets overlap");
    }

    // Hiding the weather card reflows: radio moves up to where weather was.
    const qreal radioTopBefore = rect(radioW).top();
    app.layout.setWidgetVisible(QStringLiteral("weather"), false);
    QTest::qWait(50);
    QVERIFY(rect(radioW).top() < radioTopBefore);
    QCOMPARE(rect(radioW).top(), rect(clockW).bottom() + 16.0);

    // Weather tap-to-cycle still works.
    QObject *weather = root->findChild<QObject *>(QStringLiteral("weatherWidget"));
    QVERIFY(weather);
    QVERIFY(QMetaObject::invokeMethod(weather, "nextCondition"));
    QCOMPARE(weather->property("conditionIndex").toInt(), 1);

    VERIFY_NO_QML_ERRORS();

    // "Restart": a new app on the same layout file.
    QmlTest::AppFixture restarted(layoutPath);
    QObject *root2 = restarted.load();
    QVERIFY(root2);
    QVERIFY(!root2->findChild<QQuickItem *>(QStringLiteral("widget-weather"))->isVisible());
    QVERIFY(root2->findChild<QQuickItem *>(QStringLiteral("widget-radio"))->isVisible());
    QVERIFY(root2->findChild<QQuickItem *>(QStringLiteral("widget-clock"))->isVisible());
}

/**
 * Per-widget settings: the picker's gear opens the settings page of each
 * widget, the settings take effect in the widgets (clock date, weather
 * location, radio station list, RSS feed URL) and are persisted.
 */
void TestQmlWidgets::widgetSettingsWork()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());
    QObject *root = app.load();
    QVERIFY(root);

    QObject *picker = root->findChild<QObject *>(QStringLiteral("widgetPicker"));
    QObject *settings = root->findChild<QObject *>(QStringLiteral("widgetSettings"));
    QVERIFY(picker && settings);
    QCOMPARE(settings->property("visible").toBool(), false);

    // The picker's gear emits settingsRequested(name) -> opens that settings page.
    app.layout.setWidgetVisible(QStringLiteral("radio"), true);
    app.layout.setWidgetVisible(QStringLiteral("rss"), true);
    for (const char *name : {"clock", "weather", "radio", "rss"}) {
        QVERIFY(QMetaObject::invokeMethod(picker, "settingsRequested", Qt::DirectConnection,
                                          Q_ARG(QString, QString::fromLatin1(name))));
        QCOMPARE(settings->property("visible").toBool(), true);
        QCOMPARE(settings->property("widgetName").toString(), QString::fromLatin1(name));
        QTest::qWait(50); // page Loader instantiates
        QVERIFY(QMetaObject::invokeMethod(settings, "close"));
        QCOMPARE(settings->property("visible").toBool(), false);
    }

    // Clock: hiding the date shrinks the widget.
    auto *clockW = root->findChild<QQuickItem *>(QStringLiteral("widget-clock"));
    const qreal withDate = clockW->height();
    app.layout.setWidgetSetting(QStringLiteral("clock"), QStringLiteral("showDate"), false);
    QVERIFY(clockW->height() < withDate);

    // Weather: location setting shows up in the card.
    QObject *weather = root->findChild<QObject *>(QStringLiteral("weatherWidget"));
    QVERIFY(weather);
    app.layout.setWidgetSetting(QStringLiteral("weather"), QStringLiteral("location"),
                                QStringLiteral("Berlin"));
    QCOMPARE(weather->property("location").toString(), QStringLiteral("Berlin"));
    QCOMPARE(weather->property("demo").toBool(), false);    // live by default
    QCOMPARE(weather->property("hasData").toBool(), false); // (no network in tests)
    app.layout.setWidgetSetting(QStringLiteral("weather"), QStringLiteral("demo"), true);
    QCOMPARE(weather->property("demo").toBool(), true);
    QCOMPARE(weather->property("hasData").toBool(), true); // demo values
    app.layout.setWidgetSetting(QStringLiteral("weather"), QStringLiteral("demo"), false);

    // Weather settings page: the "shown" feedback text reflects the saved location.
    QVERIFY(
        QMetaObject::invokeMethod(settings, "open", Q_ARG(QVariant, QStringLiteral("weather"))));
    QTest::qWait(100);
    QObject *shown = settings->findChild<QObject *>(QStringLiteral("weatherLocationShown"));
    QVERIFY(shown);
    QVERIFY(shown->property("text").toString().contains(QStringLiteral("Berlin")));
    // Typing (as the on-screen keyboard does: insert) auto-saves after a short pause.
    QObject *field = settings->findChild<QObject *>(QStringLiteral("weatherLocationField"));
    QVERIFY(field);
    QObject *input = field->property("input").value<QObject *>();
    QVERIFY(input);
    QVERIFY(QMetaObject::invokeMethod(input, "forceActiveFocus"));
    QVERIFY(QMetaObject::invokeMethod(input, "selectAll"));
    QVERIFY(QMetaObject::invokeMethod(input, "remove", Q_ARG(int, 0), Q_ARG(int, 99)));
    QVERIFY(QMetaObject::invokeMethod(input, "insert", Q_ARG(int, 0),
                                      Q_ARG(QString, QStringLiteral("Küssaberg"))));
    QTRY_COMPARE_WITH_TIMEOUT(
        app.layout.widgetSetting(QStringLiteral("weather"), QStringLiteral("location")).toString(),
        QStringLiteral("Küssaberg"), 3000);
    QVERIFY(shown->property("text").toString().contains(QStringLiteral("Küssaberg")));
    QCOMPARE(weather->property("location").toString(), QStringLiteral("Küssaberg"));
    QVERIFY(QMetaObject::invokeMethod(settings, "close"));

    // Radio: default list contains 80s80s, add / duplicate / remove persist.
    QObject *radio = root->findChild<QObject *>(QStringLiteral("radioWidget"));
    QVERIFY(radio);
    QCOMPARE(radio->property("stations").toList().first().toMap().value("name").toString(),
             QStringLiteral("80s80s"));
    const int before = radio->property("stations").toList().size();
    QVariantMap st;
    st[QStringLiteral("name")] = QStringLiteral("Test FM");
    st[QStringLiteral("uuid")] = QStringLiteral("abcdef12-0000-0000-0000-000000000000");
    st[QStringLiteral("url")] = QStringLiteral("http://example.org/stream");
    QVERIFY(QMetaObject::invokeMethod(radio, "addStation", Q_ARG(QVariant, st)));
    QVERIFY(QMetaObject::invokeMethod(radio, "addStation", Q_ARG(QVariant, st))); // duplicate
    QCOMPARE(radio->property("stations").toList().size(), before + 1);
    QCOMPARE(app.layout.widgetSetting(QStringLiteral("radio"), QStringLiteral("stations"))
                 .toList()
                 .size(),
             before + 1);
    QVERIFY(QMetaObject::invokeMethod(radio, "removeStation", Q_ARG(QVariant, before)));
    QCOMPARE(radio->property("stations").toList().size(), before);

    // RSS: saved feed URL is applied to the service.
    app.layout.setWidgetSetting(QStringLiteral("rss"), QStringLiteral("url"),
                                QStringLiteral("http://127.0.0.1:1/feed.xml"));
    auto *rss = app.engine->rootContext()
                    ->contextProperty(QStringLiteral("rssService"))
                    .value<RssService *>();
    QVERIFY(rss);
    QCOMPARE(rss->url().toString(), QStringLiteral("http://127.0.0.1:1/feed.xml"));

    if (qEnvironmentVariableIsSet("DUMP_UI")) {
        for (const char *name : {"radio", "rss"}) {
            QMetaObject::invokeMethod(settings, "open", Q_ARG(QVariant, QString::fromLatin1(name)));
            QTest::qWait(200);
            app.dumpUi(QStringLiteral("settings-") + QLatin1String(name), 0);
        }
    }

    VERIFY_NO_QML_ERRORS();
}

/**
 * Widget picker: radio + rss are hidden by default, the bar's widgets button
 * opens the picker, toggling shows/hides the DraggableWidget and persists.
 */
void TestQmlWidgets::widgetPickerTogglesWidgets()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());

    QObject *root = app.load();
    QVERIFY(root);

    QObject *bar = root->findChild<QObject *>(QStringLiteral("barWidget"));
    QObject *picker = root->findChild<QObject *>(QStringLiteral("widgetPicker"));
    QObject *radioW = root->findChild<QObject *>(QStringLiteral("widget-radio"));
    QObject *rssW = root->findChild<QObject *>(QStringLiteral("widget-rss"));
    QObject *clockW = root->findChild<QObject *>(QStringLiteral("widget-clock"));
    QVERIFY(bar && picker && radioW && rssW && clockW);

    QCOMPARE(picker->property("visible").toBool(), false);
    QCOMPARE(radioW->property("visible").toBool(), false);
    QCOMPARE(rssW->property("visible").toBool(), false);
    QCOMPARE(clockW->property("visible").toBool(), true);

    QVERIFY(QMetaObject::invokeMethod(bar, "widgetsRequested", Qt::DirectConnection));
    QCOMPARE(picker->property("visible").toBool(), true);

    app.layout.setWidgetVisible(QStringLiteral("radio"), true);
    app.layout.setWidgetVisible(QStringLiteral("clock"), false);
    QCOMPARE(radioW->property("visible").toBool(), true);
    QCOMPARE(clockW->property("visible").toBool(), false);

    // Radio card: stepping stations wraps around, toggle() without a network
    // must not crash (playback errors arrive asynchronously).
    QObject *radio = root->findChild<QObject *>(QStringLiteral("radioWidget"));
    QVERIFY(radio);
    QVERIFY(QMetaObject::invokeMethod(radio, "step", Q_ARG(QVariant, -1)));
    QCOMPARE(radio->property("stationIndex").toInt(),
             radio->property("stations").toList().size() - 1);

    QObject *rss = root->findChild<QObject *>(QStringLiteral("rssWidget"));
    QVERIFY(rss);

    if (qEnvironmentVariableIsSet("DUMP_UI")) {
        app.layout.setWidgetVisible(QStringLiteral("rss"), true);
        app.layout.setWidgetVisible(QStringLiteral("clock"), true);
        QTest::qWait(300);
        app.dumpUi(QStringLiteral("picker"), 0);
    }

    VERIFY_NO_QML_ERRORS();
}

QTEST_MAIN(TestQmlWidgets)
#include "tst_QmlWidgets.moc"
