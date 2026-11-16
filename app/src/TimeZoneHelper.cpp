// TimeZoneHelper.cpp: Local to UTC conversion for alarms (implementation).
#include "TimeZoneHelper.hpp"

QDateTime TimeZoneHelper::localToUtc(int localWeekday, const QTime &localTime,
                                     const QTimeZone &zone, const QDate &referenceDate)
{
    // Date of `localWeekday` within the week of referenceDate - only used to
    // determine the DST offset via `zone`.
    const QDate date = referenceDate.addDays(localWeekday - weekdayOf(referenceDate));
    const QDateTime local(date, localTime, zone); // gap/overlap resolved by the zone
    return local.toTimeZone(QTimeZone::UTC);
}

TimeZoneHelper::WeekdayTime TimeZoneHelper::localToUtcWeekday(int localWeekday,
                                                              const QTime &localTime,
                                                              const QTimeZone &zone,
                                                              const QDate &referenceDate)
{
    const QDateTime utc = localToUtc(localWeekday, localTime, zone, referenceDate);
    return {weekdayOf(utc.date()), utc.time()};
}

TimeZoneHelper::WeekdayTime TimeZoneHelper::utcToLocalWeekday(int utcWeekday, const QTime &utcTime,
                                                              const QTimeZone &zone,
                                                              const QDate &referenceDate)
{
    const QDate date = referenceDate.addDays(utcWeekday - weekdayOf(referenceDate));
    const QDateTime utc(date, utcTime, QTimeZone::UTC);
    const QDateTime local = utc.toTimeZone(zone);
    return {weekdayOf(local.date()), local.time()};
}
