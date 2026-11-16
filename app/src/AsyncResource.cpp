// AsyncResource.cpp: shared HTTP request policy and loading/error state.
#include "AsyncResource.hpp"

#include <QCoreApplication>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrlQuery>

namespace
{
constexpr int kTransferTimeoutMs = 15000;
}

AsyncResource::AsyncResource(QObject *parent)
    : QObject(parent), m_nam(new QNetworkAccessManager(this))
{
}

QUrl AsyncResource::buildUrl(const QUrl &base, const QString &path, const Query &query)
{
    QUrl url = base;
    if (!path.isEmpty())
        url.setPath(path);
    QUrlQuery q;
    for (const auto &kv : query)
        q.addQueryItem(kv.first, kv.second);
    if (!query.isEmpty())
        url.setQuery(q);
    return url;
}

QNetworkReply *AsyncResource::get(const QUrl &url, qint64 maxBytes)
{
    QNetworkRequest req(url);
    // Generic client name (some APIs ask for one), no personal data.
    const QString version = QCoreApplication::applicationVersion();
    req.setHeader(
        QNetworkRequest::UserAgentHeader,
        QStringLiteral("alarm-clock/%1").arg(version.isEmpty() ? QStringLiteral("dev") : version));
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                     QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setTransferTimeout(kTransferTimeoutMs);
    QNetworkReply *reply = m_nam->get(req);
    // Download cap: abort oversized responses instead of buffering them.
    connect(reply, &QNetworkReply::downloadProgress, reply, [reply, maxBytes](qint64 got, qint64) {
        if (got > maxBytes)
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
    return reply;
}

QNetworkReply *AsyncResource::getTracked(const QUrl &url, qint64 maxBytes)
{
    QNetworkReply *reply = get(url, maxBytes);
    m_inFlight = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (m_inFlight == reply)
            m_inFlight = nullptr;
    });
    return reply;
}

void AsyncResource::abortInFlight()
{
    if (m_inFlight)
        m_inFlight->abort();
}

void AsyncResource::setLoading(bool loading)
{
    if (loading == m_loading)
        return;
    m_loading = loading;
    emit loadingChanged();
}

void AsyncResource::setError(const QString &error)
{
    if (error == m_error)
        return;
    m_error = error;
    emit errorChanged();
}
