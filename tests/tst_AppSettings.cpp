// tst_AppSettings.cpp: Tests of the typed widget settings (defaults, persistence, change signal).
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "AppSettings.hpp"
#include "LayoutService.hpp"

/**
 * AppSettings is a typed view on LayoutService: defaults when nothing is stored, writes go to
 * the same keys (so layout.json stays compatible), every change emits changed().
 */
class TestAppSettings : public QObject
{
    Q_OBJECT
private slots:
    void defaults();
    void writesUseLayoutKeys();
    void changeSignalAndReload();
};

void TestAppSettings::defaults()
{
    QTemporaryDir dir;
    LayoutService layout(dir.filePath(QStringLiteral("layout.json")));
    AppSettings s(&layout);
    QCOMPARE(s.clockShowDate(), true);
    QCOMPARE(s.rainMinutes(), 60);
    QCOMPARE(s.volumeAlarm(), 1.0);
    QCOMPARE(s.volumeRadio(), 0.8);
    QCOMPARE(s.volumeRain(), 0.6);
    QCOMPARE(s.brightnessAuto(), true);
    QCOMPARE(s.brightnessNightStart(), 20 * 60);
    QCOMPARE(s.brightnessNightEnd(), 7 * 60);
    QVERIFY(s.rssUrl().isEmpty());
    QVERIFY(s.radioStations().isEmpty());
}

void TestAppSettings::writesUseLayoutKeys()
{
    QTemporaryDir dir;
    LayoutService layout(dir.filePath(QStringLiteral("layout.json")));
    AppSettings s(&layout);
    s.setVolumeRadio(0.25);
    s.setRainSound(QStringLiteral("regen-1.ogg"));
    s.setBrightnessNightOff(true);
    QCOMPARE(layout.widgetSetting(QStringLiteral("volume"), QStringLiteral("radio")).toDouble(),
             0.25);
    QCOMPARE(layout.widgetSetting(QStringLiteral("rain"), QStringLiteral("sound")).toString(),
             QStringLiteral("regen-1.ogg"));
    QCOMPARE(
        layout.widgetSetting(QStringLiteral("brightness"), QStringLiteral("nightOff")).toBool(),
        true);
}

void TestAppSettings::changeSignalAndReload()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("layout.json"));
    {
        LayoutService layout(path);
        AppSettings s(&layout);
        QSignalSpy spy(&s, &AppSettings::changed);
        s.setWeatherLocation(QStringLiteral("Berlin"));
        QCOMPARE(spy.count(), 1);
        s.setWeatherLocation(QStringLiteral("Berlin")); // unchanged -> no signal
        QCOMPARE(spy.count(), 1);
    }
    LayoutService again(path);
    AppSettings s2(&again);
    QCOMPARE(s2.weatherLocation(), QStringLiteral("Berlin"));
}

QTEST_GUILESS_MAIN(TestAppSettings)
#include "tst_AppSettings.moc"
