// AlarmService.cpp: Alarm storage in UTC and trigger loop (implementation).
#include "AlarmService.hpp"

#include "JsonStore.hpp"
#include "TimeZoneHelper.hpp"
#include "Weekdays.hpp"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimeZone>

namespace
{
constexpr int kMinuteMs = 60 * 1000;
constexpr int kMarginMs = 50;     // wake just after the minute boundary
constexpr int kMaxCatchUpMin = 2; // after a clock step only look back this far
constexpr int kJsonVersion = 2;   // v2: weekdaysUtc bit mask (v1: single weekdayUtc)
} // namespace

AlarmService::AlarmService(const QString &storagePath, QObject *parent)
    : QObject(parent), m_storagePath(storagePath)
{
    load();
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &AlarmService::onMinuteTick);
    m_lastCheckedUtc = QDateTime::currentDateTimeUtc();
    scheduleNextTick();
}

void AlarmService::scheduleNextTick()
{
    // One wake-up per minute, aligned to the wall clock (alarms have minute resolution).
    const QTime now = QDateTime::currentDateTimeUtc().time();
    const int intoMinute = (now.second() * 1000) + now.msec();
    m_timer.start(kMinuteMs - intoMinute + kMarginMs);
}

void AlarmService::onMinuteTick()
{
    // The Pi has no RTC: NTP steps the clock after boot, so a tick can land minutes
    // away from the expected one. Look back over the minutes in between (a short
    // gap only) so a step does not swallow an alarm, a huge jump is not replayed.
    const QDateTime now = QDateTime::currentDateTimeUtc();
    const qint64 gapMin = m_lastCheckedUtc.secsTo(now) / 60;
    if (gapMin > 1 && gapMin <= kMaxCatchUpMin) {
        for (qint64 m = gapMin - 1; m >= 1; --m)
            checkAt(now.addSecs(-m * 60));
    }
    checkAt(now);
    m_lastCheckedUtc = now;
    scheduleNextTick();
}

QString AlarmService::defaultStoragePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) +
           QStringLiteral("/alarms.json");
}

int AlarmService::localDaysToUtc(int localDays, const QTime &localTime, QTime &utcTime)
{
    if (!Weekdays::isValid(localDays) || !localTime.isValid())
        return 0;
    int utcDays = 0;
    bool first = true;
    for (int wd = TimeZoneHelper::Monday; wd <= TimeZoneHelper::Sunday; ++wd) {
        if (!Weekdays::contains(localDays, wd))
            continue;
        const auto utc = TimeZoneHelper::localToUtcWeekday(wd, localTime);
        utcDays |= 1 << utc.weekday;
        if (first) {
            utcTime =
                utc.time; // one UTC time for the whole alarm (DST offsets agree within a week)
            first = false;
        }
    }
    return utcDays;
}

quint64 AlarmService::addAlarm(int localWeekday, const QTime &localTime, const QString &label,
                               const QString &soundSource)
{
    if (!TimeZoneHelper::isValidWeekday(localWeekday))
        return 0;
    return addAlarmDays(1 << localWeekday, localTime.hour(), localTime.minute(), label,
                        soundSource);
}

quint64 AlarmService::addAlarmDays(int localDays, int localHour, int localMinute,
                                   const QString &label, const QString &soundSource)
{
    const QTime localTime(localHour, localMinute);
    QTime utcTime;
    const int utcDays = localDaysToUtc(localDays, localTime, utcTime);
    if (utcDays == 0)
        return 0;
    return addAlarmUtcDays(utcDays, utcTime, label, soundSource);
}

quint64 AlarmService::addAlarm(int localWeekday, int localHour, int localMinute,
                               const QString &label, const QString &soundSource)
{
    return addAlarm(localWeekday, QTime(localHour, localMinute), label, soundSource);
}

quint64 AlarmService::addAlarmUtc(int utcWeekday, const QTime &utcTime, const QString &label,
                                  const QString &soundSource)
{
    if (!TimeZoneHelper::isValidWeekday(utcWeekday))
        return 0;
    return addAlarmUtcDays(1 << utcWeekday, utcTime, label, soundSource);
}

quint64 AlarmService::addAlarmUtcDays(int utcDays, const QTime &utcTime, const QString &label,
                                      const QString &soundSource)
{
    if (!Weekdays::isValid(utcDays) || !utcTime.isValid())
        return 0;

    Alarm a;
    a.id = m_nextId++;
    a.weekdaysUtc = utcDays;
    a.timeUtc = QTime(utcTime.hour(), utcTime.minute()); // minute resolution
    a.label = label;
    a.soundSource = soundSource;
    m_alarms.append(a);
    save();
    emit alarmsChanged();
    return a.id;
}

bool AlarmService::updateAlarm(quint64 id, int localWeekday, const QTime &localTime,
                               const QString &label, const QString &soundSource)
{
    if (!TimeZoneHelper::isValidWeekday(localWeekday) || !localTime.isValid())
        return false;
    return updateAlarmDays(id, 1 << localWeekday, localTime.hour(), localTime.minute(), label,
                           soundSource);
}

bool AlarmService::updateAlarmDays(quint64 id, int localDays, int localHour, int localMinute,
                                   const QString &label, const QString &soundSource)
{
    QTime utcTime;
    const int utcDays = localDaysToUtc(localDays, QTime(localHour, localMinute), utcTime);
    if (utcDays == 0)
        return false;
    for (Alarm &a : m_alarms) {
        if (a.id == id) {
            a.weekdaysUtc = utcDays;
            a.timeUtc = QTime(utcTime.hour(), utcTime.minute()); // minute resolution
            a.label = label;
            a.soundSource = soundSource;
            // a.enabled is kept as-is
            save();
            emit alarmsChanged();
            return true;
        }
    }
    return false; // unknown id
}

bool AlarmService::updateAlarm(quint64 id, int localWeekday, int localHour, int localMinute,
                               const QString &label, const QString &soundSource)
{
    return updateAlarm(id, localWeekday, QTime(localHour, localMinute), label, soundSource);
}

bool AlarmService::removeAlarm(quint64 id)
{
    for (auto it = m_alarms.begin(); it != m_alarms.end(); ++it) {
        if (it->id == id) {
            m_alarms.erase(it);
            m_lastFiredMinuteUtc.remove(id);
            save();
            emit alarmsChanged();
            return true;
        }
    }
    return false;
}

bool AlarmService::acknowledge(quint64 id)
{
    for (const Alarm &a : std::as_const(m_alarms)) {
        if (a.id == id)
            return Weekdays::count(a.weekdaysUtc) > 1 ? true : setEnabled(id, false);
    }
    return false;
}

bool AlarmService::setEnabled(quint64 id, bool enabled)
{
    for (Alarm &a : m_alarms) {
        if (a.id == id) {
            if (a.enabled == enabled)
                return true; // nothing to do
            a.enabled = enabled;
            save();
            emit alarmsChanged();
            return true;
        }
    }
    return false; // unknown id
}

Alarm AlarmService::getAlarm(quint64 id) const
{
    for (const Alarm &a : m_alarms) {
        if (a.id == id)
            return a;
    }
    return Alarm{}; // id == 0 -> not found
}

QList<Alarm> AlarmService::getAlarms() const
{
    return m_alarms;
}

void AlarmService::checkAt(const QDateTime &nowUtc)
{
    const int weekday = TimeZoneHelper::weekdayOf(nowUtc.date());
    const QTime time(nowUtc.time().hour(), nowUtc.time().minute());
    const QDateTime minute(nowUtc.date(), time, QTimeZone::UTC); // dedup key

    for (const Alarm &a : m_alarms) {
        if (!a.enabled) // disarmed -> never fires
            continue;
        if (!Weekdays::contains(a.weekdaysUtc, weekday) || a.timeUtc != time)
            continue;
        if (m_lastFiredMinuteUtc.value(a.id) == minute)
            continue; // already fired this minute
        m_lastFiredMinuteUtc.insert(a.id, minute);
        emit alarmTriggered(a.id);
    }
}

//--------------------------------------------------------------------------
// Persistence (JSON, atomic write)
//--------------------------------------------------------------------------

void AlarmService::load()
{
    const QJsonObject root = JsonStore::read(m_storagePath);
    m_nextId = quint64(root.value(QStringLiteral("nextId")).toDouble(1));
    const QJsonArray arr = root.value(QStringLiteral("alarms")).toArray();
    for (const QJsonValue &v : arr) {
        bool ok = false;
        const Alarm a = fromJson(v.toObject(), ok);
        if (ok)
            m_alarms.append(a);
    }
}

bool AlarmService::save() const
{
    QJsonArray arr;
    for (const Alarm &a : m_alarms)
        arr.append(toJson(a));

    QJsonObject root;
    root[QStringLiteral("version")] = kJsonVersion;
    root[QStringLiteral("nextId")] = double(m_nextId);
    root[QStringLiteral("alarms")] = arr;
    return JsonStore::write(m_storagePath, root);
}

QJsonObject AlarmService::toJson(const Alarm &a)
{
    QJsonObject o;
    o[QStringLiteral("id")] = double(a.id);
    o[QStringLiteral("weekdaysUtc")] = a.weekdaysUtc; // bit mask, bit 0 = Monday ... bit 6 = Sunday
    o[QStringLiteral("timeUtc")] = a.timeUtc.toString(QStringLiteral("HH:mm:ss"));
    o[QStringLiteral("label")] = a.label;
    o[QStringLiteral("enabled")] = a.enabled;
    o[QStringLiteral("soundSource")] = a.soundSource;
    return o;
}

Alarm AlarmService::fromJson(const QJsonObject &o, bool &ok)
{
    ok = false;
    Alarm a;
    const quint64 id = quint64(o.value(QStringLiteral("id")).toDouble(0));
    // v2: "weekdaysUtc" bit mask, v1 files have a single "weekdayUtc" (0..6).
    int days = o.value(QStringLiteral("weekdaysUtc")).toInt(0);
    if (days == 0) {
        const int legacy = o.value(QStringLiteral("weekdayUtc")).toInt(-1);
        if (TimeZoneHelper::isValidWeekday(legacy))
            days = 1 << legacy;
    }
    const QTime time = QTime::fromString(o.value(QStringLiteral("timeUtc")).toString(),
                                         QStringLiteral("HH:mm:ss"));
    if (id == 0 || !Weekdays::isValid(days) || !time.isValid())
        return a;

    a.id = id;
    a.weekdaysUtc = days;
    a.timeUtc = QTime(time.hour(), time.minute());
    a.label = o.value(QStringLiteral("label")).toString();
    a.enabled = o.value(QStringLiteral("enabled")).toBool(true); // missing key -> armed (old files)
    a.soundSource =
        o.value(QStringLiteral("soundSource")).toString(); // missing -> silent (old files)
    ok = true;
    return a;
}
