// tst_RadioBrowserService.cpp: Unit tests for RadioBrowserService.
#include <QSignalSpy>
#include <QtTest>

#include "RadioBrowserService.hpp"

class TestRadioBrowserService : public QObject
{
    Q_OBJECT

private slots:
    void parsesStations();
    void skipsUnplayableEntries();
    void respectsMax();
    void rejectsBadUuid();
};

void TestRadioBrowserService::parsesStations()
{
    const QByteArray json = R"([
      {"name":" 80s80s Radio ","stationuuid":"1b762b21-2ec6-412a-a231-fa34a96f4f99",
       "url":"http://example.org/play.m3u","url_resolved":"http://example.org/stream",
       "country":"Germany","codec":"MP3","bitrate":192}])";
    const QVariantList l = RadioBrowserService::parseStations(json);
    QCOMPARE(l.size(), 1);
    const QVariantMap m = l[0].toMap();
    QCOMPARE(m["name"].toString(), QStringLiteral("80s80s Radio"));
    QCOMPARE(m["url"].toString(), QStringLiteral("http://example.org/stream"));
    QCOMPARE(m["uuid"].toString(), QStringLiteral("1b762b21-2ec6-412a-a231-fa34a96f4f99"));
    QCOMPARE(m["bitrate"].toInt(), 192);
}

void TestRadioBrowserService::skipsUnplayableEntries()
{
    const QByteArray json = R"([
      {"name":"no url","stationuuid":"a"},
      {"name":"","url_resolved":"http://example.org/x"},
      {"name":"ftp","url_resolved":"ftp://example.org/x"},
      {"name":"fallback to url","url":"https://example.org/y"}])";
    const QVariantList l = RadioBrowserService::parseStations(json);
    QCOMPARE(l.size(), 1);
    QCOMPARE(l[0].toMap()["url"].toString(), QStringLiteral("https://example.org/y"));
    QVERIFY(RadioBrowserService::parseStations("garbage").isEmpty());
}

void TestRadioBrowserService::respectsMax()
{
    QByteArray json = "[";
    for (int i = 0; i < 10; ++i)
        json += QByteArray(i ? "," : "") + "{\"name\":\"s\",\"url_resolved\":\"http://e.org/\"}";
    json += "]";
    QCOMPARE(RadioBrowserService::parseStations(json, 3).size(), 3);
}

void TestRadioBrowserService::rejectsBadUuid()
{
    RadioBrowserService svc(QUrl(QStringLiteral("http://127.0.0.1:1")));
    QSignalSpy spy(&svc, &RadioBrowserService::resolveFailed);
    svc.resolve(QStringLiteral("../../etc/passwd"));
    QCOMPARE(spy.count(), 1);
}

QTEST_MAIN(TestRadioBrowserService)
#include "tst_RadioBrowserService.moc"
