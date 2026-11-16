// TimeZoneService.cpp: QML wrapper for local and UTC time conversion (implementation).
#include "TimeZoneService.hpp"

#include "Weekdays.hpp"

#include "TimeZoneHelper.hpp"

#include <QDate>
#include <QLocale>
#include <QTimeZone>

TimeZoneService::TimeZoneService(QObject *parent) : QObject(parent) {}

int TimeZoneService::toLocalWeekday(int utcWeekday, const QTime &utcTime) const
{
    return TimeZoneHelper::utcToLocalWeekday(utcWeekday, utcTime).weekday;
}

QTime TimeZoneService::toLocalTime(int utcWeekday, const QTime &utcTime) const
{
    return TimeZoneHelper::utcToLocalWeekday(utcWeekday, utcTime).time;
}

QStringList TimeZoneService::getWeekdayNames() const
{
    QStringList names;
    const QLocale loc;
    for (int wd = TimeZoneHelper::Monday; wd <= TimeZoneHelper::Sunday; ++wd)
        names.append(loc.dayName(wd + 1, QLocale::ShortFormat)); // QLocale: 1 = Monday
    return names;
}

QString TimeZoneService::getWeekdayName(int weekday) const
{
    if (!TimeZoneHelper::isValidWeekday(weekday))
        return QString();
    return QLocale().dayName(weekday + 1, QLocale::ShortFormat);
}

int TimeZoneService::getTodayLocalWeekday() const
{
    return TimeZoneHelper::weekdayOf(QDate::currentDate());
}

int TimeZoneService::toLocalDays(int utcDays, const QTime &utcTime) const
{
    int local = 0;
    for (int wd = TimeZoneHelper::Monday; wd <= TimeZoneHelper::Sunday; ++wd) {
        if (!Weekdays::contains(utcDays, wd))
            continue;
        local |= 1 << TimeZoneHelper::utcToLocalWeekday(wd, utcTime).weekday;
    }
    return local;
}

QTime TimeZoneService::toLocalTimeOfDays(int utcDays, const QTime &utcTime) const
{
    for (int wd = TimeZoneHelper::Monday; wd <= TimeZoneHelper::Sunday; ++wd) {
        if (Weekdays::contains(utcDays, wd))
            return toLocalTime(wd, utcTime);
    }
    return utcTime;
}
