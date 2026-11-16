// tst_AlarmService.cpp: Unit tests for AlarmService.
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <QTimeZone>

#include "AlarmListModel.hpp"
#include "AlarmService.hpp"
#include "TimeZoneHelper.hpp"

/**
 * Unit tests for AlarmService + TimeZoneHelper.
 * Run: cmake --preset default && ctest --preset default --output-on-failure
 * (or the VS Code task "test: ctest (default)").
 */
class TestAlarmService : public QObject
{
    Q_OBJECT

private slots:
    void corruptFileIsBackedUp();
    void timezoneConversion_data();
    void timezoneConversion();
    void timezoneRoundtrip();
    void addGetListRemove();
    void addAlarmIntOverload();
    void updateAlarm();
    void alarmGadgetMeta();
    void listModelFollowsService();
    void disarmArm();
    void persistence();
    void storageDirCreated();
    void invalidInput();
    void triggerCallback();
    void multipleWeekdays();
    void multiDayInvalidMasks();
    void legacySingleWeekdayFile();
    void acknowledgeOneShotVsRepeating();
    void triggerOnMultipleWeekdays();
};

//--------------------------------------------------------------------------
// TimeZoneHelper
//--------------------------------------------------------------------------

void TestAlarmService::corruptFileIsBackedUp()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("alarms.json"));
    {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{ this is not json");
    }
    {
        AlarmService svc(path);
        QCOMPARE(svc.getAlarms().size(), 0);
        QVERIFY(svc.addAlarm(0, QTime(7, 0), QStringLiteral("neu")) != 0); // saves over the path
    }
    // The broken file was kept, the new alarm was written.
    QFile bak(path + QStringLiteral(".bak"));
    QVERIFY(bak.open(QIODevice::ReadOnly));
    QCOMPARE(bak.readAll(), QByteArray("{ this is not json"));
    AlarmService again(path);
    QCOMPARE(again.getAlarms().size(), 1);
}

void TestAlarmService::timezoneConversion_data()
{
    QTest::addColumn<QDate>("referenceDate");
    QTest::addColumn<QByteArray>("zoneId");
    QTest::addColumn<int>("localWeekday"); // 0 = Monday
    QTest::addColumn<QTime>("localTime");
    QTest::addColumn<int>("utcWeekday");
    QTest::addColumn<QTime>("utcTime");

    const QDate monWinter(2026, 1, 12); // Monday, CET (UTC+1)
    const QDate monSummer(2026, 7, 13); // Monday, CEST (UTC+2)
    const QByteArray berlin = "Europe/Berlin";

    // Winter: straightforward offset, same weekday.
    QTest::newRow("winter mon 07:30")
        << monWinter << berlin << 0 << QTime(7, 30) << 0 << QTime(6, 30);
    // Winter: Monday 00:30 local is Sunday 23:30 UTC - weekday shifts.
    QTest::newRow("winter mon 00:30 shifts to sun")
        << monWinter << berlin << 0 << QTime(0, 30) << 6 << QTime(23, 30);
    // Summer (DST): bigger offset.
    QTest::newRow("summer mon 07:30")
        << monSummer << berlin << 0 << QTime(7, 30) << 0 << QTime(5, 30);
    QTest::newRow("summer sun 23:45")
        << monSummer << berlin << 6 << QTime(23, 45) << 6 << QTime(21, 45);
    // UTC zone: identity.
    QTest::newRow("utc identity") << monWinter << QByteArray("UTC") << 2 << QTime(12, 0) << 2
                                  << QTime(12, 0);
}

void TestAlarmService::timezoneConversion()
{
    QFETCH(QDate, referenceDate);
    QFETCH(QByteArray, zoneId);
    QFETCH(int, localWeekday);
    QFETCH(QTime, localTime);
    QFETCH(int, utcWeekday);
    QFETCH(QTime, utcTime);

    const QTimeZone zone(zoneId);
    const auto utc =
        TimeZoneHelper::localToUtcWeekday(localWeekday, localTime, zone, referenceDate);
    QCOMPARE(utc.weekday, utcWeekday);
    QCOMPARE(utc.time, utcTime);
}

void TestAlarmService::timezoneRoundtrip()
{
    const QTimeZone berlin("Europe/Berlin");
    const QDate monWinter(2026, 1, 12);
    for (int wd = 0; wd <= 6; ++wd) {
        for (const QTime t : {QTime(0, 30), QTime(7, 30), QTime(23, 45)}) {
            const auto utc = TimeZoneHelper::localToUtcWeekday(wd, t, berlin, monWinter);
            const auto local =
                TimeZoneHelper::utcToLocalWeekday(utc.weekday, utc.time, berlin, monWinter);
            QCOMPARE(local.weekday, wd);
            QCOMPARE(local.time, t);
        }
    }
}

//--------------------------------------------------------------------------
// AlarmService: CRUD + disarm
//--------------------------------------------------------------------------

void TestAlarmService::addGetListRemove()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    AlarmService svc(dir.filePath(QStringLiteral("alarms.json")));

    // addAlarm takes LOCAL time, compare against the helper with the system zone
    // so the test is independent of the host TZ.
    const auto expected = TimeZoneHelper::localToUtcWeekday(2, QTime(6, 45));
    const int ewd = expected.weekday;
    const QTime et = expected.time;
    const quint64 id = svc.addAlarm(2, QTime(6, 45), QStringLiteral("Sport"),
                                    QStringLiteral("qrc:/sounds/rooster.wav"));
    QVERIFY(id != 0);
    QCOMPARE(svc.alarmCount(), 1);

    const Alarm a = svc.getAlarm(id);
    QCOMPARE(a.id, id);
    QCOMPARE(a.weekdaysUtc, 1 << ewd);
    QCOMPARE(a.timeUtc, QTime(et.hour(), et.minute())); // minute resolution
    QCOMPARE(a.label, QStringLiteral("Sport"));
    QCOMPARE(a.soundSource, QStringLiteral("qrc:/sounds/rooster.wav"));
    QVERIFY(a.enabled); // new alarms are armed by default

    // 3-arg call (no sound) still works -> empty soundSource = silent alarm
    const quint64 idSilent = svc.addAlarm(4, QTime(21, 15), QStringLiteral("leise"));
    QVERIFY(idSilent != 0);
    QCOMPARE(svc.getAlarm(idSilent).soundSource, QString());
    QCOMPARE(svc.alarmCount(), 2);

    QCOMPARE(svc.getAlarms().size(), 2);
    QCOMPARE(svc.getAlarms().first().id, id);
    QCOMPARE(svc.getAlarm(12345).id, 0ULL); // unknown id -> id 0

    QVERIFY(svc.removeAlarm(id));
    QVERIFY(svc.removeAlarm(idSilent));
    QCOMPARE(svc.alarmCount(), 0);
    QVERIFY(!svc.removeAlarm(id)); // already gone
}

void TestAlarmService::addAlarmIntOverload()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    AlarmService svc(dir.filePath(QStringLiteral("alarms.json")));

    // int hour/minute overload (the one QML uses) must behave exactly like
    // the QTime overload - compare against the helper with the system zone.
    const auto expected = TimeZoneHelper::localToUtcWeekday(5, QTime(22, 15));
    const int ewd = expected.weekday;
    const QTime et = expected.time;
    const quint64 id =
        svc.addAlarm(5, 22, 15, QStringLiteral("Overload"), QStringLiteral("file:///tmp/x.mp3"));
    QVERIFY(id != 0);
    const Alarm a = svc.getAlarm(id);
    QCOMPARE(a.weekdaysUtc, 1 << ewd);
    QCOMPARE(a.timeUtc, QTime(et.hour(), et.minute()));
    QCOMPARE(a.label, QStringLiteral("Overload"));
    QCOMPARE(a.soundSource, QStringLiteral("file:///tmp/x.mp3"));

    // invalid hour/minute -> 0
    QCOMPARE(svc.addAlarm(5, 25, 0, QStringLiteral("bad")), 0ULL);
    QCOMPARE(svc.addAlarm(5, 10, 61, QStringLiteral("bad")), 0ULL);
    QCOMPARE(svc.alarmCount(), 1);
}

void TestAlarmService::updateAlarm()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    AlarmService svc(dir.filePath(QStringLiteral("alarms.json")));

    const quint64 id = svc.addAlarmUtc(0, QTime(7, 30), QStringLiteral("alt"));
    QVERIFY(id != 0);
    QVERIFY(svc.disarm(id)); // update must KEEP the armed state

    // update via local weekday + QTime
    const auto expected = TimeZoneHelper::localToUtcWeekday(3, QTime(18, 45));
    int ewd = expected.weekday;
    QTime et = expected.time;
    QVERIFY(svc.updateAlarm(id, 3, QTime(18, 45), QStringLiteral("neu"),
                            QStringLiteral("qrc:/sounds/alarm.wav")));
    Alarm a = svc.getAlarm(id);
    QCOMPARE(a.weekdaysUtc, 1 << ewd);
    QCOMPARE(a.timeUtc, QTime(et.hour(), et.minute()));
    QCOMPARE(a.label, QStringLiteral("neu"));
    QCOMPARE(a.soundSource, QStringLiteral("qrc:/sounds/alarm.wav"));
    QVERIFY(!a.enabled); // still disarmed

    // update via the int overload (QML path), re-arm afterwards
    QVERIFY(svc.arm(id));
    const auto sunday = TimeZoneHelper::localToUtcWeekday(6, QTime(8, 0));
    ewd = sunday.weekday;
    et = sunday.time;
    QVERIFY(svc.updateAlarm(id, 6, 8, 0, QStringLiteral("So"), QString()));
    a = svc.getAlarm(id);
    QCOMPARE(a.weekdaysUtc, 1 << ewd);
    QCOMPARE(a.timeUtc, QTime(et.hour(), et.minute()));
    QCOMPARE(a.label, QStringLiteral("So"));
    QCOMPARE(a.soundSource, QString());
    QVERIFY(a.enabled); // armed state kept

    // unknown id / invalid input -> false, alarm untouched
    QVERIFY(!svc.updateAlarm(id + 999, 6, 8, 0, QStringLiteral("x"), QString()));
    QVERIFY(!svc.updateAlarm(id, 7, 8, 0, QStringLiteral("x"), QString()));
    QVERIFY(!svc.updateAlarm(id, 6, 25, 0, QStringLiteral("x"), QString()));
    a = svc.getAlarm(id);
    QCOMPARE(a.label, QStringLiteral("So"));
    QCOMPARE(svc.alarmCount(), 1);

    // persistence of the update
    AlarmService svc2(dir.filePath(QStringLiteral("alarms.json")));
    QCOMPARE(svc2.getAlarm(id).label, QStringLiteral("So"));
    QCOMPARE(svc2.getAlarm(id).soundSource, QString());
}

void TestAlarmService::listModelFollowsService()
{
    QTemporaryDir dir;
    AlarmService svc(dir.filePath(QStringLiteral("alarms.json")));
    AlarmListModel model(&svc);
    QSignalSpy reset(&model, &QAbstractItemModel::modelReset);
    QCOMPARE(model.rowCount(), 0);

    const quint64 id = svc.addAlarmDays(1, 7, 30, QStringLiteral("x"), QString());
    QVERIFY(id != 0);
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(reset.count(), 1);
    const Alarm a = model.data(model.index(0), AlarmListModel::AlarmRole).value<Alarm>();
    QCOMPARE(a.id, id);
    QCOMPARE(a.label, QStringLiteral("x"));

    QVERIFY(svc.removeAlarm(id));
    QCOMPARE(model.rowCount(), 0);
}

void TestAlarmService::alarmGadgetMeta()
{
    // Alarm is a Q_GADGET: QML reads/writes the fields through the meta
    // object (getAlarms() list model, AlarmWidget, ...). Verify the properties
    // exist and round-trip.
    const QMetaObject &mo = Alarm::staticMetaObject;
    for (const char *name : {"id", "weekdaysUtc", "timeUtc", "label", "enabled", "soundSource"})
        QVERIFY2(mo.indexOfProperty(name) >= 0, name);

    Alarm a;
    a.id = 42;
    a.weekdaysUtc = 1 << 3;
    a.timeUtc = QTime(6, 45);
    a.label = QStringLiteral("Sport");
    a.enabled = false;
    a.soundSource = QStringLiteral("file:///data/sounds/beep.mp3");

    Alarm b;
    for (int i = 0; i < mo.propertyCount(); ++i) {
        const QMetaProperty p = mo.property(i);
        QVERIFY(p.readOnGadget(&a).isValid());
        QVERIFY(p.writeOnGadget(&b, p.readOnGadget(&a)));
    }
    QCOMPARE(b.id, 42ULL);
    QCOMPARE(b.weekdaysUtc, 1 << 3);
    QCOMPARE(b.timeUtc, QTime(6, 45));
    QCOMPARE(b.label, QStringLiteral("Sport"));
    QCOMPARE(b.enabled, false);
    QCOMPARE(b.soundSource, QStringLiteral("file:///data/sounds/beep.mp3"));
}

void TestAlarmService::disarmArm()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    AlarmService svc(dir.filePath(QStringLiteral("alarms.json")));

    const quint64 id = svc.addAlarmUtc(1, QTime(8, 0), QStringLiteral("x"));
    QVERIFY(svc.getAlarm(id).enabled);

    QVERIFY(svc.disarm(id));
    QVERIFY(!svc.getAlarm(id).enabled); // still stored, just disarmed
    QCOMPARE(svc.alarmCount(), 1);
    QVERIFY(!svc.disarm(id + 999)); // unknown id -> false

    QVERIFY(svc.arm(id));
    QVERIFY(svc.getAlarm(id).enabled);

    QVERIFY(svc.setEnabled(id, false));
    QVERIFY(!svc.getAlarm(id).enabled);
    QVERIFY(svc.setEnabled(id, true));
    QVERIFY(svc.getAlarm(id).enabled);
    QVERIFY(!svc.setEnabled(id + 999, true)); // unknown id -> false
}

void TestAlarmService::persistence()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("alarms.json"));

    quint64 id1 = 0, id2 = 0, idRemoved = 0;
    {
        AlarmService svc(path);
        id1 = svc.addAlarmUtc(0, QTime(7, 30), QStringLiteral("Sport"),
                              QStringLiteral("https://stream.example.local/radio.mp3"));
        id2 = svc.addAlarmUtc(6, QTime(9, 5, 59), QStringLiteral("Sonntag")); // seconds truncated
        QVERIFY(svc.disarm(id2));
        idRemoved = svc.addAlarmUtc(3, QTime(1, 0), QStringLiteral("weg"));
        QVERIFY(svc.removeAlarm(idRemoved));
    }
    {
        AlarmService svc(path); // reload from disk
        QCOMPARE(svc.alarmCount(), 2);
        const Alarm a1 = svc.getAlarm(id1);
        QCOMPARE(a1.weekdaysUtc, 1 << 0);
        QCOMPARE(a1.timeUtc, QTime(7, 30));
        QCOMPARE(a1.label, QStringLiteral("Sport"));
        QCOMPARE(a1.soundSource, QStringLiteral("https://stream.example.local/radio.mp3"));
        QVERIFY(a1.enabled);
        const Alarm a2 = svc.getAlarm(id2);
        QCOMPARE(a2.timeUtc, QTime(9, 5));   // minute resolution
        QVERIFY(!a2.enabled);                // disarmed state persisted
        QCOMPARE(a2.soundSource, QString()); // no sound given -> silent
        // nextId survived the remove -> no id reuse (removed id stays consumed)
        QCOMPARE(svc.addAlarmUtc(2, QTime(12, 0), QStringLiteral("neu")), idRemoved + 1);
    }

    // raw JSON carries the soundSource key (and stays loadable), the file now
    // holds 3 alarms - the "neu" one was added in the reload scope above.
    QFile f(path);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
    const QJsonArray arr = root.value(QStringLiteral("alarms")).toArray();
    QCOMPARE(arr.size(), 3);
    QCOMPARE(arr.at(0).toObject().value(QStringLiteral("soundSource")).toString(),
             QStringLiteral("https://stream.example.local/radio.mp3"));
    QCOMPARE(arr.at(1).toObject().value(QStringLiteral("soundSource")).toString(), QString());
}

void TestAlarmService::storageDirCreated()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    // Path inside a NOT-yet-existing subdirectory: save() must create the
    // parent dirs (QSaveFile alone does not - fresh desktop hosts hit this
    // with the AppDataLocation default).
    const QString path = dir.filePath(QStringLiteral("sub/dir/alarms.json"));
    {
        AlarmService svc(path);
        QVERIFY(svc.addAlarmUtc(0, QTime(7, 30), QStringLiteral("x")) != 0);
        QVERIFY(QFile::exists(path));
    }
    AlarmService svc2(path); // reload from the created file
    QCOMPARE(svc2.alarmCount(), 1);
    QCOMPARE(svc2.getAlarms().first().label, QStringLiteral("x"));
}

void TestAlarmService::invalidInput()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    AlarmService svc(dir.filePath(QStringLiteral("alarms.json")));

    QCOMPARE(svc.addAlarmUtc(7, QTime(1, 0), QStringLiteral("bad weekday")), 0ULL);
    QCOMPARE(svc.addAlarmUtc(-1, QTime(1, 0), QStringLiteral("bad weekday")), 0ULL);
    QCOMPARE(svc.addAlarmUtc(0, QTime(), QStringLiteral("bad time")), 0ULL);
    QCOMPARE(svc.addAlarm(7, QTime(1, 0), QStringLiteral("bad weekday")), 0ULL);
    QCOMPARE(svc.addAlarm(0, QTime(), QStringLiteral("bad time")), 0ULL);
    QCOMPARE(svc.alarmCount(), 0);
}

//--------------------------------------------------------------------------
// Trigger callback
//--------------------------------------------------------------------------

void TestAlarmService::triggerCallback()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    AlarmService svc(dir.filePath(QStringLiteral("alarms.json")));
    QSignalSpy spy(&svc, &AlarmService::alarmTriggered);

    // Fixed instant: Wednesday 2026-03-04 10:15:30 UTC.
    const QDateTime now(QDate(2026, 3, 4), QTime(10, 15, 30), QTimeZone::UTC);
    const int wednesday = TimeZoneHelper::weekdayOf(now.date());
    const quint64 idDue = svc.addAlarmUtc(wednesday, QTime(10, 15), QStringLiteral("due"));
    const quint64 idLater = svc.addAlarmUtc(wednesday, QTime(10, 16), QStringLiteral("later"));
    const quint64 idDisarmed = svc.addAlarmUtc(wednesday, QTime(10, 15), QStringLiteral("off"));
    QVERIFY(svc.disarm(idDisarmed));

    svc.checkAt(now);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toULongLong(), idDue);

    svc.checkAt(now.addSecs(20)); // same minute: no second callback
    QCOMPARE(spy.count(), 1);

    svc.checkAt(now.addSecs(60)); // next minute: the later alarm
    QCOMPARE(spy.count(), 2);
    QCOMPARE(spy.at(1).at(0).toULongLong(), idLater);
}

//--------------------------------------------------------------------------
// Several weekdays per alarm
//--------------------------------------------------------------------------

void TestAlarmService::multipleWeekdays()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    AlarmService svc(dir.filePath(QStringLiteral("alarms.json")));

    // Mon-Fri 06:30 local: every local weekday maps to exactly one UTC weekday.
    const int localDays = 0x1f;
    const quint64 id =
        svc.addAlarmDays(localDays, 6, 30, QStringLiteral("Arbeit"), QStringLiteral("qrc:/x.wav"));
    QVERIFY(id != 0);
    const Alarm a = svc.getAlarm(id);
    int expected = 0;
    QTime utcTime;
    for (int wd = 0; wd < 5; ++wd) {
        const auto utc = TimeZoneHelper::localToUtcWeekday(wd, QTime(6, 30));
        expected |= 1 << utc.weekday;
        utcTime = utc.time;
    }
    QCOMPARE(a.weekdaysUtc, expected);
    QCOMPARE(a.timeUtc, utcTime); // one UTC time for the whole alarm
    QCOMPARE(a.label, QStringLiteral("Arbeit"));

    // Editing to the weekend replaces the whole set, keeps the armed state.
    QVERIFY(svc.disarm(id));
    QVERIFY(svc.updateAlarmDays(id, 0x60, 9, 0, QStringLiteral("Wochenende"), QString()));
    const Alarm b = svc.getAlarm(id);
    QVERIFY(b.weekdaysUtc != expected);
    QVERIFY(!b.enabled);
    // persisted as a mask and reloaded
    AlarmService again(dir.filePath(QStringLiteral("alarms.json")));
    QCOMPARE(again.getAlarm(id).weekdaysUtc, b.weekdaysUtc);
}

void TestAlarmService::multiDayInvalidMasks()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    AlarmService svc(dir.filePath(QStringLiteral("alarms.json")));
    QCOMPARE(svc.addAlarmDays(0, 7, 0, QStringLiteral("none")), 0ULL);    // no day selected
    QCOMPARE(svc.addAlarmDays(128, 7, 0, QStringLiteral("bit 7")), 0ULL); // outside Mon..Sun
    QCOMPARE(svc.addAlarmDays(-1, 7, 0, QStringLiteral("neg")), 0ULL);
    QCOMPARE(svc.addAlarmDays(1, 25, 0, QStringLiteral("time")), 0ULL);
    QVERIFY(svc.addAlarmDays(127, 7, 0, QStringLiteral("daily")) != 0);
    QVERIFY(!svc.updateAlarmDays(1, 0, 7, 0, QStringLiteral("x"), QString()));
    QCOMPARE(svc.alarmCount(), 1);
}

void TestAlarmService::legacySingleWeekdayFile()
{
    // Files written before multi-day alarms have one "weekdayUtc" per alarm.
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("alarms.json"));
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(R"({"version":1,"nextId":3,"alarms":[
        {"id":1,"weekdayUtc":2,"timeUtc":"07:30:00","label":"alt","enabled":true,"soundSource":""},
        {"id":2,"weekdayUtc":6,"timeUtc":"09:00:00","label":"So","enabled":false}]})");
    f.close();

    AlarmService svc(path);
    QCOMPARE(svc.alarmCount(), 2);
    QCOMPARE(svc.getAlarm(1).weekdaysUtc, 1 << 2);
    QCOMPARE(svc.getAlarm(2).weekdaysUtc, 1 << 6);
    QVERIFY(!svc.getAlarm(2).enabled);
}

void TestAlarmService::acknowledgeOneShotVsRepeating()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    AlarmService svc(dir.filePath(QStringLiteral("alarms.json")));
    const quint64 once = svc.addAlarmUtc(1, QTime(8, 0), QStringLiteral("einmal"));
    const quint64 repeating = svc.addAlarmUtcDays(0x1f, QTime(8, 0), QStringLiteral("werktags"));
    QVERIFY(svc.acknowledge(once));
    QVERIFY(!svc.getAlarm(once).enabled); // one weekday: disarmed (as before)
    QVERIFY(svc.acknowledge(repeating));
    QVERIFY(svc.getAlarm(repeating).enabled); // several weekdays: stays armed
    QVERIFY(!svc.acknowledge(999));
}

void TestAlarmService::triggerOnMultipleWeekdays()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    AlarmService svc(dir.filePath(QStringLiteral("alarms.json")));
    QSignalSpy spy(&svc, &AlarmService::alarmTriggered);

    const QDateTime now(QDate(2026, 3, 4), QTime(10, 15, 30), QTimeZone::UTC); // a Wednesday
    const int today = TimeZoneHelper::weekdayOf(now.date());
    const int other = (today + 3) % 7;
    const QTime t(10, 15);
    // fires: today is one of several selected days, must NOT fire: other days only
    const quint64 hit = svc.addAlarmUtcDays((1 << today) | (1 << other), t, QStringLiteral("hit"));
    const quint64 miss = svc.addAlarmUtcDays(1 << other, t, QStringLiteral("miss"));

    svc.checkAt(now);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toULongLong(), hit);
    QVERIFY(spy.at(0).at(0).toULongLong() != miss);
}

QTEST_GUILESS_MAIN(TestAlarmService)
#include "tst_AlarmService.moc"
