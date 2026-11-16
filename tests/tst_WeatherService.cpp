// tst_WeatherService.cpp: Unit tests for WeatherService.
#include <QtTest>

#include "WeatherService.hpp"

class TestWeatherService : public QObject
{
    Q_OBJECT

private slots:
    void parsesGeocode();
    void geocodeNotFound();
    void parsesForecast();
    void rejectsGarbage();
    void liveLookup();
};

void TestWeatherService::parsesGeocode()
{
    const auto p = WeatherService::parseGeocode(
        R"({"results":[{"name":"Berlin","latitude":52.52437,"longitude":13.41053}]})");
    QVERIFY(p.valid);
    QCOMPARE(p.name, QStringLiteral("Berlin"));
    QVERIFY(qAbs(p.lat - 52.52437) < 1e-6);
}

void TestWeatherService::geocodeNotFound()
{
    QVERIFY(!WeatherService::parseGeocode(R"({"generationtime_ms":0.1})").valid);
    QVERIFY(!WeatherService::parseGeocode(R"({"results":[]})").valid);
    QVERIFY(!WeatherService::parseGeocode("garbage").valid);
}

void TestWeatherService::parsesForecast()
{
    const QByteArray json = R"({
      "current":{"temperature_2m":9.2,"apparent_temperature":5.2,"relative_humidity_2m":78,
                 "wind_speed_10m":20.0,"weather_code":80},
      "daily":{"time":["2026-12-24","2026-12-25","2026-12-26","2026-12-27","2026-12-28"],
               "weather_code":[80,61,61,3,61],
               "temperature_2m_max":[9.2,8.2,11.1,8.7,7.9],
               "temperature_2m_min":[5.5,5.2,8.0,6.4,5.0]}})";
    const QVariantMap m = WeatherService::parseForecast(json);
    QCOMPARE(m["temperature"].toInt(), 9);
    QCOMPARE(m["feelsLike"].toInt(), 5);
    QCOMPARE(m["humidity"].toInt(), 78);
    QCOMPARE(m["windKmh"].toInt(), 20);
    QCOMPARE(m["code"].toInt(), 80);
    const QVariantList fc = m["forecast"].toList();
    QCOMPARE(fc.size(), 4);                                           // the 4 days after today
    QCOMPARE(fc[0].toMap()["day"].toString(), QStringLiteral("Fri")); // 2026-12-25
    QCOMPARE(fc[0].toMap()["high"].toInt(), 8);
    QCOMPARE(fc[0].toMap()["low"].toInt(), 5);
    QCOMPARE(fc[2].toMap()["code"].toInt(), 3);
}

void TestWeatherService::rejectsGarbage()
{
    QVERIFY(WeatherService::parseForecast("garbage").isEmpty());
    QVERIFY(WeatherService::parseForecast(R"({"current":{}})").isEmpty());
}

// Network smoke test against the real Open-Meteo API (generic city, no user
// data). Opt-in: ALARMCLOCK_LIVE_TESTS=1 ctest -R WeatherService
void TestWeatherService::liveLookup()
{
    if (qEnvironmentVariable("ALARMCLOCK_LIVE_TESTS") != QStringLiteral("1"))
        QSKIP("set ALARMCLOCK_LIVE_TESTS=1 to run");
    WeatherService svc;
    svc.setLocation(QStringLiteral("Berlin"));
    QTRY_VERIFY_WITH_TIMEOUT(svc.hasData() || !svc.error().isEmpty(), 20000);
    QVERIFY2(svc.error().isEmpty(), qPrintable(svc.error()));
    QCOMPARE(svc.resolvedName(), QStringLiteral("Berlin"));
    QCOMPARE(svc.data().value(QStringLiteral("forecast")).toList().size(), 4);
    qInfo() << "live:" << svc.data();
}

QTEST_MAIN(TestWeatherService)
#include "tst_WeatherService.moc"
