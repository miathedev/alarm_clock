// TimeZoneHelper.hpp: Local to UTC conversion for alarms.
#pragma once

#include <QDate>
#include <QDateTime>
#include <QTime>
#include <QTimeZone>

/**
 * Helper for all local<->UTC conversions of alarm times.
 *
 * Weekday encoding: 0 = Monday ... 6 = Sunday (= QDate::dayOfWeek() - 1).
 *
 * DST (Sommerzeit) is handled by QTimeZone: pass the zone the user sets
 * alarms in - default is the system zone (Europe/Berlin on the Pi).
 *
 * Note: a weekday+time alone has no date, so the conversion picks the date
 * of that weekday in the week of `referenceDate` (default: today) purely to
 * know which DST offset applies. For alarm semantics only the offset
 * matters, not the concrete date.
 */
class TimeZoneHelper
{
public:
    static constexpr int Monday = 0;
    static constexpr int Sunday = 6;

    static bool isValidWeekday(int weekday) { return weekday >= Monday && weekday <= Sunday; }

    /// LOCAL weekday+time -> the corresponding UTC datetime.
    static QDateTime localToUtc(int localWeekday, const QTime &localTime,
                                const QTimeZone &zone = QTimeZone::systemTimeZone(),
                                const QDate &referenceDate = QDate::currentDate());

    /// A weekday (0 = Monday) together with a time of day.
    struct WeekdayTime
    {
        int weekday = 0;
        QTime time;
    };

    /// LOCAL weekday+time -> UTC weekday + UTC time (the stored form).
    /// The weekday can shift (e.g. Monday 00:30 Europe/Berlin in winter
    /// is Sunday 23:30 UTC).
    static WeekdayTime localToUtcWeekday(int localWeekday, const QTime &localTime,
                                         const QTimeZone &zone = QTimeZone::systemTimeZone(),
                                         const QDate &referenceDate = QDate::currentDate());

    /// Inverse of localToUtcWeekday(): UTC weekday+time -> local weekday + local time.
    static WeekdayTime utcToLocalWeekday(int utcWeekday, const QTime &utcTime,
                                         const QTimeZone &zone = QTimeZone::systemTimeZone(),
                                         const QDate &referenceDate = QDate::currentDate());

    /// 0 = Monday ... 6 = Sunday for a date.
    static int weekdayOf(const QDate &date) { return date.dayOfWeek() - 1; }
};
