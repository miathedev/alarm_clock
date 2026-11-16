// tst_BacklightService.cpp: Unit tests for BacklightService.
#include <QSignalSpy>
#include <QtTest>

#include "BacklightService.hpp"

class TestBacklightService : public QObject
{
    Q_OBJECT
private slots:
    void defaultsDimFromTwentyHundred();
    void windowWrapsPastMidnight();
    void windowWithoutWrapAndEmptyWindow();
    void valuesAreClamped();
    void manualOverrideWins();
    void rawValueIsPerceptual();
    void sleepNowUntilTouch();
    void nightOffProperty();
};

void TestBacklightService::defaultsDimFromTwentyHundred()
{
    BacklightService b;
    QCOMPARE(b.schedule().percentAt(QTime(12, 0)), 100);
    QCOMPARE(b.schedule().percentAt(QTime(19, 59)), 100);
    QCOMPARE(b.schedule().percentAt(QTime(20, 0)), 20); // dims at 20:00
    QCOMPARE(b.schedule().percentAt(QTime(3, 0)), 20);
    QCOMPARE(b.schedule().percentAt(QTime(6, 59)), 20);
    QCOMPARE(b.schedule().percentAt(QTime(7, 0)), 100);
}

void TestBacklightService::windowWrapsPastMidnight()
{
    BacklightService b;
    b.setDayPercent(80);
    b.setNightPercent(10);
    b.setNightStartMinute(22 * 60 + 30);
    b.setNightEndMinute(6 * 60);
    QCOMPARE(b.schedule().percentAt(QTime(22, 29)), 80);
    QCOMPARE(b.schedule().percentAt(QTime(22, 30)), 10);
    QCOMPARE(b.schedule().percentAt(QTime(23, 59)), 10);
    QCOMPARE(b.schedule().percentAt(QTime(0, 0)), 10);
    QCOMPARE(b.schedule().percentAt(QTime(5, 59)), 10);
    QCOMPARE(b.schedule().percentAt(QTime(6, 0)), 80);
}

void TestBacklightService::windowWithoutWrapAndEmptyWindow()
{
    BacklightService b;
    b.setNightPercent(30);
    b.setNightStartMinute(13 * 60); // siesta 13:00-15:00
    b.setNightEndMinute(15 * 60);
    QCOMPARE(b.schedule().percentAt(QTime(12, 59)), 100);
    QCOMPARE(b.schedule().percentAt(QTime(14, 0)), 30);
    QCOMPARE(b.schedule().percentAt(QTime(15, 0)), 100);
    b.setNightEndMinute(13 * 60); // start == end: never dimmed
    QCOMPARE(b.schedule().percentAt(QTime(13, 30)), 100);
}

void TestBacklightService::valuesAreClamped()
{
    BacklightService b;
    b.setDayPercent(500);
    b.setNightPercent(0); // never fully black
    b.setNightStartMinute(-5);
    b.setNightEndMinute(5000);
    QCOMPARE(b.dayPercent(), 100);
    QCOMPARE(b.nightPercent(), 1);
    QCOMPARE(b.nightStartMinute(), 0);
    QCOMPARE(b.nightEndMinute(), 1439);
}

void TestBacklightService::manualOverrideWins()
{
    BacklightService b;
    b.setManualPercent(40);
    QCOMPARE(b.percent(), 40);
    b.setManualPercent(-1);
    QCOMPARE(b.percent(), b.schedule().percentAt(QTime::currentTime()));
}

void TestBacklightService::rawValueIsPerceptual()
{
    // raw = max * (p/100)^2: the low end is really dark, 100 % = full PWM.
    QCOMPARE(BacklightDevice::rawFor(100, 255), 255);
    QCOMPARE(BacklightDevice::rawFor(50, 255), 64);
    QCOMPARE(BacklightDevice::rawFor(20, 255), 10);
    QCOMPARE(BacklightDevice::rawFor(5, 255), 1); // old linear 5 % was 13
    QCOMPARE(BacklightDevice::rawFor(1, 255), 1); // never 0 unless "off"
    QCOMPARE(BacklightDevice::rawFor(0, 255), 0); // screen off
    QCOMPARE(BacklightDevice::rawFor(50, 0), 0);  // no hardware
}

void TestBacklightService::nightOffProperty()
{
    BacklightService b;
    QVERIFY(!b.nightOff());
    QSignalSpy spy(&b, &BacklightService::scheduleChanged);
    b.setNightOff(true);
    QVERIFY(b.nightOff());
    QCOMPARE(spy.count(), 1);
    b.setNightOff(true); // no change, no signal
    QCOMPARE(spy.count(), 1);
    QVERIFY(b.schedule().isNightAt(QTime(23, 0))); // default window 20:00-07:00
    QVERIFY(!b.schedule().isNightAt(QTime(12, 0)));
    // freshly touched: screen is on even in the night window (30 s wake)
    b.poke();
    QVERIFY(b.screenOn());
}

void TestBacklightService::sleepNowUntilTouch()
{
    BacklightService b;
    QVERIFY(b.screenOn());
    b.sleepNow();
    QVERIFY(!b.screenOn());
    QCOMPARE(b.dimLevel(), 0.0);
    b.sleepNow(); // idempotent
    QVERIFY(!b.screenOn());
    b.poke(); // a touch wakes it
    QVERIFY(b.screenOn());
}

QTEST_GUILESS_MAIN(TestBacklightService)
#include "tst_BacklightService.moc"
