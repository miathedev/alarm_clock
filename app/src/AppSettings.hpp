// AppSettings.hpp: typed access to the persisted widget settings for QML.
#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

class LayoutService;

/**
 * Typed view on the widget settings stored by LayoutService (layout.json).
 *
 * Every setting is a property with its default value, so QML never spells a
 * "widget/key" string or repeats a default. All properties share one change
 * signal, a binding re-reads when any setting changes (cheap, they are few).
 * The keys and the file format are exactly those of LayoutService.
 */
class AppSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool clockShowDate READ clockShowDate WRITE setClockShowDate NOTIFY changed)
    Q_PROPERTY(QString weatherLocation READ weatherLocation WRITE setWeatherLocation NOTIFY changed)
    Q_PROPERTY(bool weatherDemo READ weatherDemo WRITE setWeatherDemo NOTIFY changed)
    Q_PROPERTY(QString rainSound READ rainSound WRITE setRainSound NOTIFY changed)
    Q_PROPERTY(int rainMinutes READ rainMinutes WRITE setRainMinutes NOTIFY changed)
    Q_PROPERTY(QString rssUrl READ rssUrl WRITE setRssUrl NOTIFY changed)
    Q_PROPERTY(qreal volumeAlarm READ volumeAlarm WRITE setVolumeAlarm NOTIFY changed)
    Q_PROPERTY(qreal volumeRadio READ volumeRadio WRITE setVolumeRadio NOTIFY changed)
    Q_PROPERTY(qreal volumeRain READ volumeRain WRITE setVolumeRain NOTIFY changed)
    Q_PROPERTY(bool brightnessAuto READ brightnessAuto WRITE setBrightnessAuto NOTIFY changed)
    Q_PROPERTY(qreal brightnessLevel READ brightnessLevel WRITE setBrightnessLevel NOTIFY changed)
    Q_PROPERTY(
        qreal brightnessDayLevel READ brightnessDayLevel WRITE setBrightnessDayLevel NOTIFY changed)
    Q_PROPERTY(qreal brightnessNightLevel READ brightnessNightLevel WRITE setBrightnessNightLevel
                   NOTIFY changed)
    Q_PROPERTY(int brightnessNightStart READ brightnessNightStart WRITE setBrightnessNightStart
                   NOTIFY changed)
    Q_PROPERTY(
        int brightnessNightEnd READ brightnessNightEnd WRITE setBrightnessNightEnd NOTIFY changed)
    Q_PROPERTY(
        bool brightnessNightOff READ brightnessNightOff WRITE setBrightnessNightOff NOTIFY changed)
    Q_PROPERTY(QVariantList radioStations READ radioStations WRITE setRadioStations NOTIFY changed)

public:
    explicit AppSettings(LayoutService *layout, QObject *parent = nullptr);

    bool clockShowDate() const;
    void setClockShowDate(bool value);
    QString weatherLocation() const;
    void setWeatherLocation(QString value);
    bool weatherDemo() const;
    void setWeatherDemo(bool value);
    QString rainSound() const;
    void setRainSound(QString value);
    int rainMinutes() const;
    void setRainMinutes(int value);
    QString rssUrl() const;
    void setRssUrl(QString value);
    qreal volumeAlarm() const;
    void setVolumeAlarm(qreal value);
    qreal volumeRadio() const;
    void setVolumeRadio(qreal value);
    qreal volumeRain() const;
    void setVolumeRain(qreal value);
    bool brightnessAuto() const;
    void setBrightnessAuto(bool value);
    qreal brightnessLevel() const;
    void setBrightnessLevel(qreal value);
    qreal brightnessDayLevel() const;
    void setBrightnessDayLevel(qreal value);
    qreal brightnessNightLevel() const;
    void setBrightnessNightLevel(qreal value);
    int brightnessNightStart() const;
    void setBrightnessNightStart(int value);
    int brightnessNightEnd() const;
    void setBrightnessNightEnd(int value);
    bool brightnessNightOff() const;
    void setBrightnessNightOff(bool value);
    /// Radio stations ({name, uuid, url}), empty = use the built-in defaults.
    QVariantList radioStations() const;
    void setRadioStations(const QVariantList &stations);

signals:
    void changed();

private:
    QVariant value(const char *widget, const char *key, const QVariant &fallback) const;
    void store(const char *widget, const char *key, const QVariant &value);

    LayoutService *m_layout;
};
