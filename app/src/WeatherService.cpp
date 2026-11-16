// WeatherService.cpp: Open-Meteo geocoding and forecast (implementation).
#include "WeatherService.hpp"

#include <QDate>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QNetworkReply>

namespace
{
constexpr int kRefreshMinutes = 15;
constexpr qint64 kMaxReplyBytes = 1024 * 1024;
constexpr int kForecastDays = 5; // today + 4
} // namespace

WeatherService::WeatherService(const QUrl &geocodeBase, const QUrl &forecastBase, QObject *parent)
    : AsyncResource(parent), m_geoBase(geocodeBase), m_forecastBase(forecastBase)
{
    m_timer.setInterval(kRefreshMinutes * 60 * 1000);
    connect(&m_timer, &QTimer::timeout, this, &WeatherService::refresh);
}

QUrl WeatherService::defaultGeocodeBase()
{
    return QUrl(qEnvironmentVariable("ALARMCLOCK_GEOCODE_API",
                                     QStringLiteral("https://geocoding-api.open-meteo.com")));
}

QUrl WeatherService::defaultForecastBase()
{
    return QUrl(qEnvironmentVariable("ALARMCLOCK_WEATHER_API",
                                     QStringLiteral("https://api.open-meteo.com")));
}

WeatherService::Place WeatherService::parseGeocode(const QByteArray &json)
{
    Place p;
    const QJsonArray results =
        QJsonDocument::fromJson(json).object().value(QStringLiteral("results")).toArray();
    if (results.isEmpty())
        return p;
    const QJsonObject o = results.first().toObject();
    if (!o.contains(QStringLiteral("latitude")) || !o.contains(QStringLiteral("longitude")))
        return p;
    p.name = o.value(QStringLiteral("name")).toString();
    p.lat = o.value(QStringLiteral("latitude")).toDouble();
    p.lon = o.value(QStringLiteral("longitude")).toDouble();
    p.valid = true;
    return p;
}

QVariantMap WeatherService::parseForecast(const QByteArray &json)
{
    const QJsonObject root = QJsonDocument::fromJson(json).object();
    const QJsonObject cur = root.value(QStringLiteral("current")).toObject();
    const QJsonObject daily = root.value(QStringLiteral("daily")).toObject();
    if (!cur.contains(QStringLiteral("temperature_2m")))
        return {};

    QVariantMap m;
    m[QStringLiteral("temperature")] =
        qRound(cur.value(QStringLiteral("temperature_2m")).toDouble());
    m[QStringLiteral("feelsLike")] =
        qRound(cur.value(QStringLiteral("apparent_temperature")).toDouble());
    m[QStringLiteral("humidity")] =
        qRound(cur.value(QStringLiteral("relative_humidity_2m")).toDouble());
    m[QStringLiteral("windKmh")] = qRound(cur.value(QStringLiteral("wind_speed_10m")).toDouble());
    m[QStringLiteral("code")] = cur.value(QStringLiteral("weather_code")).toInt();

    // Forecast strip: the 4 days after today (index 0 = today).
    const QJsonArray days = daily.value(QStringLiteral("time")).toArray();
    const QJsonArray codes = daily.value(QStringLiteral("weather_code")).toArray();
    const QJsonArray hi = daily.value(QStringLiteral("temperature_2m_max")).toArray();
    const QJsonArray lo = daily.value(QStringLiteral("temperature_2m_min")).toArray();
    const QLocale english(QLocale::English); // the UI is English, independent of the device locale
    QVariantList fc;
    for (int i = 1; i < days.size() && fc.size() < kForecastDays - 1; ++i) {
        const QDate d = QDate::fromString(days.at(i).toString(), Qt::ISODate);
        if (!d.isValid() || i >= codes.size() || i >= hi.size() || i >= lo.size())
            continue;
        QVariantMap day;
        day[QStringLiteral("day")] = english.dayName(d.dayOfWeek(), QLocale::ShortFormat);
        day[QStringLiteral("code")] = codes.at(i).toInt();
        day[QStringLiteral("high")] = qRound(hi.at(i).toDouble());
        day[QStringLiteral("low")] = qRound(lo.at(i).toDouble());
        fc.append(day);
    }
    m[QStringLiteral("forecast")] = fc;
    return m;
}

void WeatherService::setLocation(const QString &name)
{
    const QString n = name.trimmed();
    if (n == m_location)
        return;
    m_location = n;
    m_place = Place();
    emit locationChanged();
    abortInFlight();
    if (m_location.isEmpty()) {
        m_timer.stop();
        m_data.clear();
        emit dataChanged();
        setError(QString());
        return;
    }
    m_timer.start();
    refresh();
}

void WeatherService::fail(const QString &message)
{
    setLoading(false);
    setError(message);
}

void WeatherService::refresh()
{
    if (m_location.isEmpty() || loading())
        return;
    setLoading(true);
    if (m_place.valid) {
        fetchForecast();
        return;
    }
    // Step 1: place name -> coordinates.
    QNetworkReply *reply =
        getTracked(buildUrl(m_geoBase, QStringLiteral("/v1/search"),
                            {{QStringLiteral("name"), m_location},
                             {QStringLiteral("count"), QStringLiteral("1")},
                             {QStringLiteral("language"), QStringLiteral("de")},
                             {QStringLiteral("format"), QStringLiteral("json")}}),
                   kMaxReplyBytes);
    const QString asked = m_location;
    connect(reply, &QNetworkReply::finished, this, [this, reply, asked]() {
        if (asked != m_location) { // location changed meanwhile -> start over
            setLoading(false);
            refresh();
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            fail(reply->errorString());
            return;
        }
        const Place p = parseGeocode(reply->readAll());
        if (!p.valid) {
            fail(tr("Place not found: %1").arg(asked));
            return;
        }
        m_place = p;
        fetchForecast();
    });
}

void WeatherService::fetchForecast()
{
    // Step 2: current conditions + 5 daily entries (today + 4).
    QNetworkReply *reply = getTracked(
        buildUrl(m_forecastBase, QStringLiteral("/v1/forecast"),
                 {{QStringLiteral("latitude"), QString::number(m_place.lat, 'f', 4)},
                  {QStringLiteral("longitude"), QString::number(m_place.lon, 'f', 4)},
                  {QStringLiteral("current"),
                   QStringLiteral("temperature_2m,apparent_temperature,relative_humidity_2m,"
                                  "wind_speed_10m,weather_code")},
                  {QStringLiteral("daily"),
                   QStringLiteral("weather_code,temperature_2m_max,temperature_2m_min")},
                  {QStringLiteral("timezone"), QStringLiteral("auto")},
                  {QStringLiteral("forecast_days"), QString::number(kForecastDays)}}),
        kMaxReplyBytes);
    const QString asked = m_location;
    connect(reply, &QNetworkReply::finished, this, [this, reply, asked]() {
        if (asked != m_location) {
            setLoading(false);
            refresh();
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            fail(reply->errorString());
            return;
        }
        const QVariantMap d = parseForecast(reply->readAll());
        if (d.isEmpty()) {
            fail(tr("Unexpected weather data"));
            return;
        }
        m_data = d;
        setLoading(false);
        setError(QString());
        emit dataChanged();
    });
}
