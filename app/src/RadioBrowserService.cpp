// RadioBrowserService.cpp: Radio-browser.info station search (implementation).
#include "RadioBrowserService.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QRegularExpression>

namespace
{
constexpr qint64 kMaxReplyBytes = 2 * 1024 * 1024;
constexpr int kMaxResults = 25;
} // namespace

RadioBrowserService::RadioBrowserService(const QUrl &apiBase, QObject *parent)
    : AsyncResource(parent), m_base(apiBase)
{
}

QUrl RadioBrowserService::defaultApiBase()
{
    return QUrl(qEnvironmentVariable("ALARMCLOCK_RADIO_API",
                                     QStringLiteral("https://de1.api.radio-browser.info")));
}

QUrl RadioBrowserService::apiUrl(const QString &path, const Query &query) const
{
    return buildUrl(m_base, path, query);
}

QVariantList RadioBrowserService::parseStations(const QByteArray &json, int maxItems)
{
    QVariantList out;
    const QJsonArray arr = QJsonDocument::fromJson(json).array();
    for (const QJsonValue &v : arr) {
        const QJsonObject o = v.toObject();
        QString url = o.value(QStringLiteral("url_resolved")).toString();
        if (url.isEmpty())
            url = o.value(QStringLiteral("url")).toString();
        const QString scheme = QUrl(url).scheme();
        if (o.value(QStringLiteral("name")).toString().trimmed().isEmpty() ||
            (scheme != QStringLiteral("http") && scheme != QStringLiteral("https")))
            continue;
        QVariantMap m;
        m[QStringLiteral("name")] = o.value(QStringLiteral("name")).toString().trimmed();
        m[QStringLiteral("uuid")] = o.value(QStringLiteral("stationuuid")).toString();
        m[QStringLiteral("url")] = url;
        m[QStringLiteral("country")] = o.value(QStringLiteral("country")).toString();
        m[QStringLiteral("codec")] = o.value(QStringLiteral("codec")).toString();
        m[QStringLiteral("bitrate")] = o.value(QStringLiteral("bitrate")).toInt();
        out.append(m);
        if (out.size() >= maxItems)
            break;
    }
    return out;
}

void RadioBrowserService::search(const QString &query)
{
    const QString q = query.trimmed();
    const quint64 id = ++m_searchId;
    abortInFlight(); // newer search wins
    if (q.isEmpty()) {
        setLoading(false);
        m_results.clear();
        emit resultsChanged();
        setError(QString());
        return;
    }
    setLoading(true);
    setError(QString());

    QNetworkReply *reply =
        getTracked(apiUrl(QStringLiteral("/json/stations/search"),
                          {{QStringLiteral("name"), q},
                           {QStringLiteral("limit"), QString::number(kMaxResults)},
                           {QStringLiteral("hidebroken"), QStringLiteral("true")},
                           {QStringLiteral("order"), QStringLiteral("clickcount")},
                           {QStringLiteral("reverse"), QStringLiteral("true")}}),
                   kMaxReplyBytes);
    connect(reply, &QNetworkReply::finished, this, [this, reply, id]() {
        if (id != m_searchId)
            return; // superseded by a newer search
        setLoading(false);
        if (reply->error() == QNetworkReply::OperationCanceledError)
            return;
        if (reply->error() != QNetworkReply::NoError) {
            setError(reply->errorString());
            return;
        }
        m_results = parseStations(reply->readAll(), kMaxResults);
        emit resultsChanged();
        if (m_results.isEmpty())
            setError(tr("No stations found"));
    });
}

void RadioBrowserService::resolve(const QString &uuid)
{
    // Only a UUID may end up in the request path.
    static const QRegularExpression uuidRe(QStringLiteral("^[0-9a-fA-F-]{8,64}$"));
    if (!uuidRe.match(uuid).hasMatch()) {
        emit resolveFailed(uuid, tr("Invalid station id"));
        return;
    }
    QNetworkReply *reply = get(apiUrl(QStringLiteral("/json/url/") + uuid), kMaxReplyBytes);
    connect(reply, &QNetworkReply::finished, this, [this, reply, uuid]() {
        if (reply->error() != QNetworkReply::NoError) {
            emit resolveFailed(uuid, reply->errorString());
            return;
        }
        const QUrl url(QJsonDocument::fromJson(reply->readAll())
                           .object()
                           .value(QStringLiteral("url"))
                           .toString());
        if (url.scheme() != QStringLiteral("http") && url.scheme() != QStringLiteral("https"))
            emit resolveFailed(uuid, tr("Station has no stream URL"));
        else
            emit resolved(uuid, url);
    });
}
