// AsyncResource.hpp: shared base of the services that fetch data over HTTP.
#pragma once

#include <QList>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPair>
#include <QString>
#include <QUrl>

class QNetworkReply;

/**
 * Common part of WeatherService, RssService and RadioBrowserService:
 *  - `loading` / `error` properties (change-only signals),
 *  - one place that builds requests (user agent, 15 s timeout, redirect
 *    policy, download size cap),
 *  - tracking of the single in-flight reply so a newer request can abort it.
 *
 * Subclasses decide "is this reply still wanted" themselves, by capturing
 * what they asked for (see RssService::refresh), never by looking at
 * reply->url() (redirects change it).
 */
class AsyncResource : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    using Query = QList<QPair<QString, QString>>;

    explicit AsyncResource(QObject *parent = nullptr);

    bool loading() const { return m_loading; }
    QString error() const { return m_error; }

signals:
    void loadingChanged();
    void errorChanged();

protected:
    /// base + path + query items, as one URL.
    static QUrl buildUrl(const QUrl &base, const QString &path, const Query &query = {});

    /// GET with the shared request policy. The reply is deleted after
    /// `finished` (do not call deleteLater yourself).
    QNetworkReply *get(const QUrl &url, qint64 maxBytes);
    /// Like get(), and remembers the reply as the in-flight one.
    QNetworkReply *getTracked(const QUrl &url, qint64 maxBytes);
    /// Aborts the in-flight reply (its finished handler still runs).
    void abortInFlight();

    void setLoading(bool loading);
    void setError(const QString &error);

private:
    QNetworkAccessManager *m_nam = nullptr;
    QNetworkReply *m_inFlight = nullptr;
    bool m_loading = false;
    QString m_error;
};
