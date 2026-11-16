// LayoutService.hpp: Widget visibility and settings (layout.json).
#pragma once

#include <QObject>
#include <QString>
#include <QVariant>
#include <QVariantMap>

/**
 * Persists which start-page widgets the user enabled (WidgetPicker) and the
 * per-widget settings (WidgetSettings: radio stations, feed URL, ...) as a JSON
 * file, so the choices survive app/container restarts. The widgets themselves
 * are laid out dynamically (Main.qml stacks the visible ones in a Column), so
 * no positions are stored.
 *
 * Storage layout:
 *   { "version": 2, "visibility": { "radio": true, "weather": false },
 *     "settings": { "rss": { "url": "https://..." }, "radio": { "stations": [ ... ] } } }
 *
 * Pure storage service - it does NOT know which widgets exist. Like
 * AlarmService: path injectable for tests, default AppDataLocation/layout.json
 * (main.cpp redirects to /data on the Pi).
 */
class LayoutService : public QObject
{
    Q_OBJECT

public:
    explicit LayoutService(const QString &storagePath = defaultStoragePath(),
                           QObject *parent = nullptr);

    /// Default JSON storage location: <AppDataLocation>/layout.json
    static QString defaultStoragePath();

    /// Whether a widget is shown on the start page. Widgets never toggled
    /// return `defaultVisible` (so new widgets can ship hidden by default).
    Q_INVOKABLE bool isWidgetVisible(const QString &widgetName, bool defaultVisible = true) const;

    /// Show/hide a widget (persisted) and emit widgetVisibleChanged.
    Q_INVOKABLE void setWidgetVisible(const QString &widgetName, bool visible);

    /// Per-widget setting (any JSON-able value), `defaultValue` when never set.
    Q_INVOKABLE QVariant widgetSetting(const QString &widgetName, const QString &key,
                                       const QVariant &defaultValue = QVariant()) const;

    /// Stores + persists a setting and emits widgetSettingChanged (only when
    /// the value actually changed).
    Q_INVOKABLE void setWidgetSetting(const QString &widgetName, const QString &key,
                                      const QVariant &value);

signals:
    void widgetSettingChanged(const QString &widgetName, const QString &key);
    void widgetVisibleChanged(const QString &widgetName, bool visible);

private:
    void load();
    bool save() const;

    QString m_storagePath;
    // widgetName -> bool (explicit user choice only)
    QVariantMap m_visibility;
    // widgetName -> { key -> value }
    QVariantMap m_settings;
};
