// tst_RssService.cpp: Unit tests for RssService.
#include <QtTest>

#include "RssService.hpp"

class TestRssService : public QObject
{
    Q_OBJECT

private slots:
    void parsesRss2();
    void parsesAtom();
    void imageTitleIsNotChannelTitle();
    void atomPrefersAlternateLink();
    void respectsMaxItems();
    void rejectsGarbage();
};

void TestRssService::parsesRss2()
{
    const QByteArray xml = R"(<?xml version="1.0"?>
<rss version="2.0"><channel>
  <title>Demo  News</title>
  <image><title>Logo</title></image>
  <item><title>First</title><link>https://example.org/1</link></item>
  <item><title><![CDATA[Second & more]]></title><link>https://example.org/2</link></item>
</channel></rss>)";
    const auto feed = RssService::parseFeed(xml);
    QVERIFY(feed.valid);
    QCOMPARE(feed.title, QStringLiteral("Demo News"));
    QCOMPARE(feed.items.size(), 2);
    QCOMPARE(feed.items[1].toMap()["title"].toString(), QStringLiteral("Second & more"));
    QCOMPARE(feed.items[0].toMap()["link"].toString(), QStringLiteral("https://example.org/1"));
}

void TestRssService::parsesAtom()
{
    const QByteArray xml = R"(<feed xmlns="http://www.w3.org/2005/Atom">
  <title>Atom Demo</title>
  <entry><title>Entry A</title><link href="https://example.org/a"/></entry>
</feed>)";
    const auto feed = RssService::parseFeed(xml);
    QVERIFY(feed.valid);
    QCOMPARE(feed.title, QStringLiteral("Atom Demo"));
    QCOMPARE(feed.items.size(), 1);
    QCOMPARE(feed.items[0].toMap()["link"].toString(), QStringLiteral("https://example.org/a"));
}

void TestRssService::imageTitleIsNotChannelTitle()
{
    const auto feed =
        RssService::parseFeed("<rss><channel><image><title>Logo</title></image><title>Real</title>"
                              "<item><title>A</title></item></channel></rss>");
    QCOMPARE(feed.title, QStringLiteral("Real"));
}

void TestRssService::atomPrefersAlternateLink()
{
    const auto feed = RssService::parseFeed(
        "<feed><title>t</title><entry><title>E</title>"
        "<link rel=\"enclosure\" href=\"https://example.org/file.mp3\"/>"
        "<link rel=\"alternate\" href=\"https://example.org/page\"/></entry></feed>");
    QCOMPARE(feed.items[0].toMap()["link"].toString(), QStringLiteral("https://example.org/page"));
}

void TestRssService::respectsMaxItems()
{
    QByteArray xml = "<rss><channel><title>t</title>";
    for (int i = 0; i < 20; ++i)
        xml += "<item><title>n" + QByteArray::number(i) + "</title></item>";
    xml += "</channel></rss>";
    QCOMPARE(RssService::parseFeed(xml, 5).items.size(), 5);
}

void TestRssService::rejectsGarbage()
{
    QVERIFY(!RssService::parseFeed("<html><body>nope</body></html>").valid);
    QVERIFY(!RssService::parseFeed("").valid);
}

QTEST_APPLESS_MAIN(TestRssService)
#include "tst_RssService.moc"
