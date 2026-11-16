// WeatherService.hpp: Open-Meteo geocoding and forecast.
#pragma once

#include "AsyncResource.hpp"
#include <QByteArray>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>

/**
 * Live weather for the weather widget, from Open-Meteo (https://open-meteo.com,
 * free, no API key, data CC BY 4.0).
 *
 * Flow: place name (setLocation) -> geocoding API -> lat/lon -> forecast API.
 * `data` = { temperature, feelsLike, humidity, windKmh, code (WMO),
 *            forecast: [ { day, code, high, low } x 4 ] } - empty until the
 * first successful load. `resolvedName` is the place the geocoder found.
 * Refreshes every 15 minutes, refresh() forces a reload. Errors end up in
 * `error` while the last good data stays available.
 *
 * Only the place name the user configured is sent to the API.
 */
class WeatherService : public AsyncResource
{
    Q_OBJECT
    Q_PROPERTY(QString location READ location WRITE setLocation NOTIFY locationChanged)
    Q_PROPERTY(QString resolvedName READ resolvedName NOTIFY dataChanged)
    Q_PROPERTY(QVariantMap data READ data NOTIFY dataChanged)
    Q_PROPERTY(bool hasData READ hasData NOTIFY dataChanged)

public:
    explicit WeatherService(const QUrl &geocodeBase = defaultGeocodeBase(),
                            const QUrl &forecastBase = defaultForecastBase(),
                            QObject *parent = nullptr);

    static QUrl defaultGeocodeBase();
    static QUrl defaultForecastBase();

    struct Place
    {
        QString name;
        double lat = 0, lon = 0;
        bool valid = false;
    };
    /// Pure parsers (no network).
    static Place parseGeocode(const QByteArray &json);
    /// Returns an empty map when the document is not a usable forecast.
    static QVariantMap parseForecast(const QByteArray &json);

    QString location() const { return m_location; }
    void setLocation(const QString &name);
    QString resolvedName() const { return m_place.name; }
    QVariantMap data() const { return m_data; }
    bool hasData() const { return !m_data.isEmpty(); }

    Q_INVOKABLE void refresh();

signals:
    void locationChanged();
    void dataChanged();

private:
    void fetchForecast();
    void fail(const QString &message);

    QTimer m_timer;
    QUrl m_geoBase, m_forecastBase;
    QString m_location;
    Place m_place; // geocoding result for m_location
    QVariantMap m_data;
};
