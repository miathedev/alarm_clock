// RssService.hpp: RSS and Atom feed fetch and parse.
#pragma once

#include "AsyncResource.hpp"
#include <QByteArray>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QUrl>
#include <QVariantList>

/**
 * Fetches an RSS 2.0 / Atom feed and exposes the headlines to QML.
 *
 * items: list of { title, link } maps (newest first, at most maxItems).
 * Refreshes on start and every refreshMinutes, refresh() forces a reload.
 * Network/parse problems end up in `error` (empty = ok) - the previous
 * items stay visible so a flaky connection doesn't blank the widget.
 */
class RssService : public AsyncResource
{
    Q_OBJECT
    Q_PROPERTY(QUrl url READ url WRITE setUrl NOTIFY urlChanged)
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)
    Q_PROPERTY(QString feedTitle READ feedTitle NOTIFY itemsChanged)

public:
    explicit RssService(const QUrl &url = QUrl(), QObject *parent = nullptr);

    /// Parse result of a feed document.
    struct Feed
    {
        QString title;
        QVariantList items; // { title, link }
        bool valid = false;
    };
    /// Pure parser (no network) - RSS 2.0 <item> and Atom <entry>.
    static Feed parseFeed(const QByteArray &xml, int maxItems = 10);

    QUrl url() const { return m_url; }
    void setUrl(const QUrl &url);
    QVariantList items() const { return m_items; }
    QString feedTitle() const { return m_feedTitle; }

    Q_INVOKABLE void refresh();

signals:
    void urlChanged();
    void itemsChanged();

private:
    QTimer m_timer;
    QUrl m_url;
    QVariantList m_items;
    QString m_feedTitle;
};
