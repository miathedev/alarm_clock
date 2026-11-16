// tst_TimeZoneService.cpp: Unit tests for TimeZoneService.
#include <QDate>
#include <QTimeZone>
#include <QtTest>

#include "TimeZoneHelper.hpp"
#include "TimeZoneService.hpp"

/**
 * Unit tests for TimeZoneService (the QML-facing wrapper around
 * TimeZoneHelper). Expected values are computed with TimeZoneHelper +
 * the system zone, so the tests are independent of the host TZ.
 * Run: cmake --preset default && ctest --preset default --output-on-failure
 */
class TestTimeZoneService : public QObject
{
    Q_OBJECT

private slots:
    void weekdayNames();
    void weekdayNameInvalid();
    void toLocal_data();
    void toLocal();
    void todayLocalWeekday();
    void daysMaskRoundtrip();
};

void TestTimeZoneService::weekdayNames()
{
    TimeZoneService svc;
    const QStringList names = svc.getWeekdayNames();
    QCOMPARE(names.size(), 7);
    for (const QString &n : names)
        QVERIFY(!n.isEmpty());
    for (int wd = 0; wd <= 6; ++wd)
        QCOMPARE(svc.getWeekdayName(wd), names.at(wd));
}

void TestTimeZoneService::weekdayNameInvalid()
{
    TimeZoneService svc;
    QCOMPARE(svc.getWeekdayName(-1), QString());
    QCOMPARE(svc.getWeekdayName(7), QString());
}

void TestTimeZoneService::toLocal_data()
{
    QTest::addColumn<int>("utcWeekday");
    QTest::addColumn<QTime>("utcTime");

    QTest::newRow("mon 06:30") << 0 << QTime(6, 30);
    QTest::newRow("sun 23:30") << 6 << QTime(23, 30);
    QTest::newRow("wed 12:00") << 2 << QTime(12, 0);
}

void TestTimeZoneService::toLocal()
{
    QFETCH(int, utcWeekday);
    QFETCH(QTime, utcTime);

    TimeZoneService svc;
    const auto exp = TimeZoneHelper::utcToLocalWeekday(utcWeekday, utcTime);

    QCOMPARE(svc.toLocalWeekday(utcWeekday, utcTime), exp.weekday);
    QCOMPARE(svc.toLocalTime(utcWeekday, utcTime), exp.time);
}

void TestTimeZoneService::todayLocalWeekday()
{
    TimeZoneService svc;
    QCOMPARE(svc.getTodayLocalWeekday(), TimeZoneHelper::weekdayOf(QDate::currentDate()));
    QVERIFY(svc.getTodayLocalWeekday() >= 0 && svc.getTodayLocalWeekday() <= 6);
}

void TestTimeZoneService::daysMaskRoundtrip()
{
    TimeZoneService svc;
    // local Mon-Fri 12:00 -> UTC mask -> back to the same local mask (noon: no weekday shift)
    // (stored form is built by AlarmService, here: noon UTC keeps every weekday)
    QCOMPARE(svc.toLocalDays(0x1f, QTime(12, 0)), 0x1f);
    QCOMPARE(svc.toLocalDays(0x40, QTime(12, 0)), 0x40);
    QCOMPARE(svc.toLocalTimeOfDays(0, QTime(12, 0)), QTime(12, 0)); // empty mask: unchanged
}

QTEST_GUILESS_MAIN(TestTimeZoneService)
#include "tst_TimeZoneService.moc"
