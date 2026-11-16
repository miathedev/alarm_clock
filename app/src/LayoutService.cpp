// LayoutService.cpp: Widget visibility and settings (layout.json) (implementation).
#include "LayoutService.hpp"

#include "JsonStore.hpp"

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

namespace
{
constexpr int kJsonVersion = 2;
}

LayoutService::LayoutService(const QString &storagePath, QObject *parent)
    : QObject(parent), m_storagePath(storagePath)
{
    load();
}

QString LayoutService::defaultStoragePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) +
           QStringLiteral("/layout.json");
}

bool LayoutService::isWidgetVisible(const QString &widgetName, bool defaultVisible) const
{
    return m_visibility.value(widgetName, defaultVisible).toBool();
}

void LayoutService::setWidgetVisible(const QString &widgetName, bool visible)
{
    if (m_visibility.contains(widgetName) && m_visibility.value(widgetName).toBool() == visible)
        return;
    m_visibility[widgetName] = visible;
    save();
    emit widgetVisibleChanged(widgetName, visible);
}

QVariant LayoutService::widgetSetting(const QString &widgetName, const QString &key,
                                      const QVariant &defaultValue) const
{
    return m_settings.value(widgetName).toMap().value(key, defaultValue);
}

void LayoutService::setWidgetSetting(const QString &widgetName, const QString &key,
                                     const QVariant &value)
{
    QVariantMap forWidget = m_settings.value(widgetName).toMap();
    if (forWidget.contains(key) && forWidget.value(key) == value)
        return;
    forWidget[key] = value;
    m_settings[widgetName] = forWidget;
    save();
    emit widgetSettingChanged(widgetName, key);
}

void LayoutService::load()
{
    m_visibility.clear();
    m_settings.clear();
    const QJsonObject root = JsonStore::read(m_storagePath);
    m_settings = root.value(QStringLiteral("settings")).toObject().toVariantMap();
    const QJsonObject vis = root.value(QStringLiteral("visibility")).toObject();
    for (auto it = vis.constBegin(); it != vis.constEnd(); ++it)
        m_visibility[it.key()] = it.value().toBool(true);
}

bool LayoutService::save() const
{
    QJsonObject root;
    root[QStringLiteral("version")] = kJsonVersion;
    QJsonObject vis;
    for (auto it = m_visibility.constBegin(); it != m_visibility.constEnd(); ++it)
        vis[it.key()] = it.value().toBool();
    root[QStringLiteral("visibility")] = vis;
    root[QStringLiteral("settings")] = QJsonObject::fromVariantMap(m_settings);
    return JsonStore::write(m_storagePath, root);
}
