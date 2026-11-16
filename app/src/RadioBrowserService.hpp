// RadioBrowserService.hpp: Radio-browser.info station search.
#pragma once

#include "AsyncResource.hpp"
#include <QByteArray>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QVariantList>

/**
 * Internet radio directory client for https://www.radio-browser.info (free,
 * community-run station database).
 *
 *  - search(query): fills `results` with { name, uuid, url, country, codec,
 *    bitrate } (most popular first). A newer search cancels the previous one.
 *  - resolve(uuid): asks the directory for the CURRENT stream URL of a station
 *    (many stations use per-session tokens, so stored URLs go stale, this also
 *    counts the click, as the API etiquette asks) -> resolved(uuid, url) or
 *    resolveFailed(uuid, message).
 *
 * API host: env ALARMCLOCK_RADIO_API (default https://de1.api.radio-browser.info).
 */
class RadioBrowserService : public AsyncResource
{
    Q_OBJECT
    Q_PROPERTY(QVariantList results READ results NOTIFY resultsChanged)
    Q_PROPERTY(bool searching READ loading NOTIFY loadingChanged)

public:
    explicit RadioBrowserService(const QUrl &apiBase = defaultApiBase(), QObject *parent = nullptr);

    static QUrl defaultApiBase();

    /// Pure parser for /json/stations/... replies (skips entries without a
    /// playable http(s) URL).
    static QVariantList parseStations(const QByteArray &json, int maxItems = 25);

    QVariantList results() const { return m_results; }

    Q_INVOKABLE void search(const QString &query);
    Q_INVOKABLE void resolve(const QString &uuid);

signals:
    void resultsChanged();
    void resolved(const QString &uuid, const QUrl &url);
    void resolveFailed(const QString &uuid, const QString &message);

private:
    QUrl apiUrl(const QString &path, const Query &query = {}) const;

    quint64 m_searchId = 0; // newest search wins
    QUrl m_base;
    QVariantList m_results;
};
