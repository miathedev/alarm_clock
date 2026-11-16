// AppSettings.cpp: typed access to the persisted widget settings for QML (implementation).
#include "AppSettings.hpp"

#include "LayoutService.hpp"

AppSettings::AppSettings(LayoutService *layout, QObject *parent) : QObject(parent), m_layout(layout)
{
    connect(layout, &LayoutService::widgetSettingChanged, this, &AppSettings::changed);
}

QVariant AppSettings::value(const char *widget, const char *key, const QVariant &fallback) const
{
    return m_layout->widgetSetting(QLatin1String(widget), QLatin1String(key), fallback);
}

void AppSettings::store(const char *widget, const char *key, const QVariant &value)
{
    m_layout->setWidgetSetting(QLatin1String(widget), QLatin1String(key), value);
}

bool AppSettings::clockShowDate() const
{
    return value("clock", "showDate", true).toBool();
}

void AppSettings::setClockShowDate(bool v)
{
    store("clock", "showDate", v);
}

QString AppSettings::weatherLocation() const
{
    return value("weather", "location", QString()).toString();
}

void AppSettings::setWeatherLocation(QString v)
{
    store("weather", "location", v);
}

bool AppSettings::weatherDemo() const
{
    return value("weather", "demo", false).toBool();
}

void AppSettings::setWeatherDemo(bool v)
{
    store("weather", "demo", v);
}

QString AppSettings::rainSound() const
{
    return value("rain", "sound", QString()).toString();
}

void AppSettings::setRainSound(QString v)
{
    store("rain", "sound", v);
}

int AppSettings::rainMinutes() const
{
    return value("rain", "minutes", 60).toInt();
}

void AppSettings::setRainMinutes(int v)
{
    store("rain", "minutes", v);
}

QString AppSettings::rssUrl() const
{
    return value("rss", "url", QString()).toString();
}

void AppSettings::setRssUrl(QString v)
{
    store("rss", "url", v);
}

qreal AppSettings::volumeAlarm() const
{
    return value("volume", "alarm", 1.0).toReal();
}

void AppSettings::setVolumeAlarm(qreal v)
{
    store("volume", "alarm", v);
}

qreal AppSettings::volumeRadio() const
{
    return value("volume", "radio", 0.8).toReal();
}

void AppSettings::setVolumeRadio(qreal v)
{
    store("volume", "radio", v);
}

qreal AppSettings::volumeRain() const
{
    return value("volume", "rain", 0.6).toReal();
}

void AppSettings::setVolumeRain(qreal v)
{
    store("volume", "rain", v);
}

bool AppSettings::brightnessAuto() const
{
    return value("brightness", "auto", true).toBool();
}

void AppSettings::setBrightnessAuto(bool v)
{
    store("brightness", "auto", v);
}

qreal AppSettings::brightnessLevel() const
{
    return value("brightness", "level", 0.8).toReal();
}

void AppSettings::setBrightnessLevel(qreal v)
{
    store("brightness", "level", v);
}

qreal AppSettings::brightnessDayLevel() const
{
    return value("brightness", "dayLevel", 1.0).toReal();
}

void AppSettings::setBrightnessDayLevel(qreal v)
{
    store("brightness", "dayLevel", v);
}

qreal AppSettings::brightnessNightLevel() const
{
    return value("brightness", "nightLevel", 0.19).toReal();
}

void AppSettings::setBrightnessNightLevel(qreal v)
{
    store("brightness", "nightLevel", v);
}

int AppSettings::brightnessNightStart() const
{
    return value("brightness", "nightStart", 20 * 60).toInt();
}

void AppSettings::setBrightnessNightStart(int v)
{
    store("brightness", "nightStart", v);
}

int AppSettings::brightnessNightEnd() const
{
    return value("brightness", "nightEnd", 7 * 60).toInt();
}

void AppSettings::setBrightnessNightEnd(int v)
{
    store("brightness", "nightEnd", v);
}

bool AppSettings::brightnessNightOff() const
{
    return value("brightness", "nightOff", false).toBool();
}

void AppSettings::setBrightnessNightOff(bool v)
{
    store("brightness", "nightOff", v);
}

QVariantList AppSettings::radioStations() const
{
    return value("radio", "stations", QVariantList()).toList();
}

void AppSettings::setRadioStations(const QVariantList &stations)
{
    store("radio", "stations", stations);
}
