// TimeZoneService.hpp: QML wrapper for local and UTC time conversion.
#pragma once

#include <QObject>
#include <QStringList>
#include <QTime>

/**
 * QML-facing wrapper around TimeZoneHelper (which is C++-only statics).
 * Exposed as the context property "timeZone" in main.cpp.
 *
 * Purpose: alarms are STORED in UTC, but the user thinks in local time
 * (Sommerzeit etc.). The QML widgets (AlarmConfigureWidget list, AlarmWidget)
 * use this service to display UTC weekday+time as local weekday+time, and to
 * render weekday names for the picker.
 *
 * Weekday encoding everywhere: 0 = Monday ... 6 = Sunday.
 */
class TimeZoneService : public QObject
{
    Q_OBJECT

public:
    explicit TimeZoneService(QObject *parent = nullptr);

    /// UTC weekday+time -> LOCAL weekday (0 = Monday ... 6 = Sunday, DST-aware).
    Q_INVOKABLE int toLocalWeekday(int utcWeekday, const QTime &utcTime) const;

    /// UTC weekday+time -> LOCAL time of day (DST-aware).
    Q_INVOKABLE QTime toLocalTime(int utcWeekday, const QTime &utcTime) const;

    /// UTC weekday mask + UTC time -> LOCAL weekday mask (each set day converted,
    /// DST-aware). Bit 0 = Monday ... bit 6 = Sunday.
    Q_INVOKABLE int toLocalDays(int utcDays, const QTime &utcTime) const;

    /// UTC weekday mask + UTC time -> LOCAL time of day (of the first set day).
    Q_INVOKABLE QTime toLocalTimeOfDays(int utcDays, const QTime &utcTime) const;

    /// Localized short weekday names, index 0 = Monday ... 6 = Sunday ("Mon"..."Sun" in English).
    Q_INVOKABLE QStringList getWeekdayNames() const;

    /// Short localized name for one weekday (0 = Monday ... 6 = Sunday).
    Q_INVOKABLE QString getWeekdayName(int weekday) const;

    /// Today's weekday in local time (0 = Monday ... 6 = Sunday).
    Q_INVOKABLE int getTodayLocalWeekday() const;
};
