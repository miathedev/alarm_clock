// tst_QmlAlarm.cpp: Offscreen tests of the alarm UI: form, default beep, sound picker and the
// ringing flow.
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
 * Offscreen tests of the alarm UI: form, default beep, sound picker and the ringing flow.
 * All QML runtime errors are captured (see QmlTestSupport.hpp) and asserted empty.
 * Screenshots: DUMP_UI=/tmp/ui writes /tmp/ui-<name>.png.
 */
class TestQmlAlarm : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QmlTest::installErrorHandler(); }
    void cleanupTestCase() { QmlTest::removeErrorHandler(); }
    void alarmFormMultiWeekday();
    void alarmWithoutSoundBeeps();
    void fileBrowserWorks();
    void alarmFlow();
};

void TestQmlAlarm::alarmFormMultiWeekday()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());
    QObject *root = app.load();
    QVERIFY(root);
    QObject *form = root->findChild<QObject *>(QStringLiteral("configureWidget"));
    QVERIFY(form);
    QVERIFY(QMetaObject::invokeMethod(form, "open"));

    // default: today only
    QCOMPARE(form->property("selDays").toInt(), 1 << (QDate::currentDate().dayOfWeek() - 1));

    form->setProperty("selDays", 0); // nothing selected -> refused
    QVERIFY(QMetaObject::invokeMethod(form, "saveAlarm"));
    QCOMPARE(app.alarms.alarmCount(), 0);

    form->setProperty("selDays", 0x1f); // Mon-Fri
    form->setProperty("selHour", 6);
    form->setProperty("selMinute", 30);
    QVERIFY(QMetaObject::invokeMethod(form, "saveAlarm"));
    QCOMPARE(app.alarms.alarmCount(), 1);
    const Alarm a = app.alarms.getAlarms().first();
    QCOMPARE(QString::number(app.tz.toLocalDays(a.weekdaysUtc, a.timeUtc)), QString::number(0x1f));
    QCOMPARE(app.tz.toLocalTimeOfDays(a.weekdaysUtc, a.timeUtc), QTime(6, 30));

    // editing loads the whole set back into the form
    QVariant alarmVar = QVariant::fromValue(a);
    QVERIFY(QMetaObject::invokeMethod(form, "startEdit", Q_ARG(QVariant, alarmVar)));
    QCOMPARE(form->property("selDays").toInt(), 0x1f);

    // STOP of a repeating alarm keeps it armed
    QVERIFY(app.alarms.acknowledge(a.id));
    QVERIFY(app.alarms.getAlarm(a.id).enabled);

    VERIFY_NO_QML_ERRORS();
}

/**
 * Alarm form: several weekdays can be selected, saving stores ONE alarm with a
 * weekday set, saving without any weekday is refused, STOP of a repeating alarm
 * keeps it armed.
 */
void TestQmlAlarm::alarmWithoutSoundBeeps()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());
    QObject *root = app.load();
    QVERIFY(root);

    // new form: the default beep is preselected
    QObject *form = root->findChild<QObject *>(QStringLiteral("configureWidget"));
    QVERIFY(form);
    QVERIFY(QMetaObject::invokeMethod(form, "open"));
    QCOMPARE(form->property("selSound").toString(), QStringLiteral("qrc:/sounds/alarm.wav"));

    // an alarm WITHOUT a sound (old data / API) must still ring with the beep
    const quint64 id = app.alarms.addAlarm(1, QTime(7, 0), QStringLiteral("stumm"));
    QVERIFY(id != 0);
    QCOMPARE(app.alarms.getAlarm(id).soundSource, QString());
    QObject *alarmW = root->findChild<QObject *>(QStringLiteral("alarmWidget"));
    QVERIFY(alarmW);
    QVERIFY(QMetaObject::invokeMethod(alarmW, "trigger",
                                      Q_ARG(QVariant, QVariant::fromValue(int(id)))));
    QCOMPARE(app.sound.source(), QUrl(QStringLiteral("qrc:/sounds/alarm.wav")));
    QVERIFY(QMetaObject::invokeMethod(alarmW, "closeAlarm"));
    VERIFY_NO_QML_ERRORS();
}

void TestQmlAlarm::fileBrowserWorks()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());
    // Folder with one audio file + one subfolder.
    QFile f(app.dir.filePath(QStringLiteral("beep.mp3")));
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write("x");
    QVERIFY(QDir(app.dir.path()).mkdir(QStringLiteral("sub")));

    QObject *root = app.load();
    QVERIFY(root);

    // Realistic UI flow: the FileBrowser lives inside the configure widget,
    // so open that first (a child of an invisible item reports visible=false).
    QObject *configure = root->findChild<QObject *>(QStringLiteral("configureWidget"));
    QVERIFY(configure);
    QVERIFY(QMetaObject::invokeMethod(configure, "open"));

    QObject *fb = root->findChild<QObject *>(QStringLiteral("fileBrowser"));
    QVERIFY(fb);
    QVERIFY(QMetaObject::invokeMethod(fb, "open", Q_ARG(QVariant, QVariant(app.dir.path()))));
    QCOMPARE(fb->property("visible").toBool(), true);
    QCOMPARE(fb->property("folder").toString(), app.dir.path());

    QObject *fileList = root->findChild<QObject *>(QStringLiteral("fileList"));
    QVERIFY(fileList);
    QTest::qWait(500);                                // FolderListModel populates asynchronously
    QCOMPARE(fileList->property("count").toInt(), 2); // file + subfolder

    if (qEnvironmentVariableIsSet("DUMP_UI")) {
        QTest::qWait(300); // let the delegates polish before grabbing
        app.dumpUi(QStringLiteral("filebrowser"), 0);
    }

    // Regression: the delegate must bind its roles via required properties -
    // `model.fileURL` inside a delegate resolves to the view's model property
    // and used to throw "TypeError: Cannot call method 'toString' of undefined".
    VERIFY_NO_QML_ERRORS();
}

void TestQmlAlarm::alarmFlow()
{
    QmlTest::AppFixture app;
    QVERIFY(app.dir.isValid());

    QObject *root = app.load();
    QVERIFY(root);
    QObject *alarmW = root->findChild<QObject *>(QStringLiteral("alarmWidget"));
    QVERIFY(alarmW);
    QCOMPARE(alarmW->property("visible").toBool(), false);

    // The alarm is added AFTER the engine loaded, so the Connections in
    // Main.qml are already in place. A fixed instant drives the service tick.
    const QDateTime due(QDate(2026, 3, 4), QTime(10, 15, 30), QTimeZone::UTC);
    app.alarms.addAlarmUtc(TimeZoneHelper::weekdayOf(due.date()), QTime(10, 15),
                           QStringLiteral("integration"));
    app.alarms.checkAt(due);

    // The callback chain fired and the AlarmWidget took over the screen.
    QCOMPARE(alarmW->property("visible").toBool(), true);
    const int shownId = alarmW->property("alarmId").toInt();
    QVERIFY(shownId != 0);

    app.dumpUi(QStringLiteral("alarm"));

    // STOP: widget closes, sound stopped, alarm disarmed.
    QVERIFY(QMetaObject::invokeMethod(alarmW, "closeAlarm"));
    QCOMPARE(alarmW->property("visible").toBool(), false);
    QCOMPARE(app.sound.isPlaying(), false);
    QVERIFY(!app.alarms.getAlarm(quint64(shownId)).enabled);

    VERIFY_NO_QML_ERRORS();
}

QTEST_MAIN(TestQmlAlarm)
#include "tst_QmlAlarm.moc"
