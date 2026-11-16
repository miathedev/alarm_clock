// RssService.cpp: RSS and Atom feed fetch and parse (implementation).
#include "RssService.hpp"

#include <QNetworkReply>
#include <QXmlStreamReader>

namespace
{
constexpr int kRefreshMinutes = 15;
constexpr qint64 kMaxFeedBytes = 2 * 1024 * 1024; // sanity cap for the Pi
} // namespace

RssService::RssService(const QUrl &url, QObject *parent) : AsyncResource(parent), m_url(url)
{
    m_timer.setInterval(kRefreshMinutes * 60 * 1000);
    connect(&m_timer, &QTimer::timeout, this, &RssService::refresh);
    if (m_url.isValid() && !m_url.isEmpty()) {
        m_timer.start();
        // Deferred: QML bindings should be in place before the first result.
        QTimer::singleShot(0, this, &RssService::refresh);
    }
}

void RssService::setUrl(const QUrl &url)
{
    if (url == m_url)
        return;
    m_url = url;
    emit urlChanged();
    abortInFlight(); // drop the old URL's in-flight result (its handler sees the URL changed)
    if (m_url.isEmpty()) {
        m_timer.stop();
    } else {
        m_timer.start();
        refresh();
    }
}

void RssService::refresh()
{
    if (loading() || m_url.isEmpty())
        return;
    setLoading(true);

    const QUrl asked = m_url;
    QNetworkReply *reply = getTracked(asked, kMaxFeedBytes);
    connect(reply, &QNetworkReply::finished, this, [this, reply, asked]() {
        setLoading(false);
        if (asked != m_url) { // URL changed meanwhile -> load the new one
            refresh();
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            setError(reply->errorString());
            return;
        }
        const Feed feed = parseFeed(reply->readAll());
        if (!feed.valid) {
            setError(tr("Not a valid feed"));
            return;
        }
        setError(QString());
        m_feedTitle = feed.title;
        m_items = feed.items;
        emit itemsChanged();
    });
}

RssService::Feed RssService::parseFeed(const QByteArray &xml, int maxItems)
{
    Feed feed;
    QXmlStreamReader r(xml);
    bool inItem = false;
    bool inImage = false; // <image><title> must not become the channel title
    QString itemTitle, itemLink;

    while (!r.atEnd()) {
        r.readNext();
        if (r.isStartElement()) {
            const QStringView name = r.name();
            if (name == u"rss" || name == u"feed" || name == u"RDF")
                feed.valid = true;
            else if (name == u"image") {
                inImage = true;
            } else if (name == u"item" || name == u"entry") {
                inItem = true;
                itemTitle.clear();
                itemLink.clear();
            } else if (name == u"title") {
                const QString t =
                    r.readElementText(QXmlStreamReader::IncludeChildElements).simplified();
                if (inItem)
                    itemTitle = t;
                else if (!inImage && feed.title.isEmpty())
                    feed.title = t;
            } else if (name == u"link" && inItem) {
                // Atom: <link href="..."/>, RSS: <link>text</link>
                const QString href = r.attributes().value(QStringLiteral("href")).toString();
                const QString rel = r.attributes().value(QStringLiteral("rel")).toString();
                const QString text =
                    r.readElementText(QXmlStreamReader::IncludeChildElements).trimmed();
                const bool alternate = rel.isEmpty() || rel == QStringLiteral("alternate");
                if (itemLink.isEmpty() && alternate)
                    itemLink = href.isEmpty() ? text : href;
            }
        } else if (r.isEndElement() && r.name() == u"image") {
            inImage = false;
        } else if (r.isEndElement() && (r.name() == u"item" || r.name() == u"entry")) {
            inItem = false;
            if (!itemTitle.isEmpty() && feed.items.size() < maxItems) {
                QVariantMap m;
                m[QStringLiteral("title")] = itemTitle;
                m[QStringLiteral("link")] = itemLink;
                feed.items.append(m);
            }
        }
    }
    if (r.hasError())
        feed.valid = feed.valid && !feed.items.isEmpty(); // keep partial results
    return feed;
}
