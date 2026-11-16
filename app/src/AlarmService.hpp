// AlarmService.hpp: Alarm storage in UTC and trigger loop.
#pragma once

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QTime>
#include <QTimer>

#include "Alarm.hpp"

/**
 * Stores any number of alarms and fires a callback when one is due.
 *
 * Each alarm = set of weekdays (bit mask, bit 0 = Monday ... bit 6 = Sunday) + time + free-text
 * label + an audio resource (Alarm::soundSource - local path, qrc:/... or https://.... empty =
 * built-in beep). Alarms are ALWAYS persisted and compared in UTC. addAlarm() takes LOCAL time
 * (DST-aware via the system zone) and converts it to UTC internally (TimeZoneHelper). The weekday
 * can shift in that conversion (Mon 00:30 Europe/Berlin winter = Sun 23:30 UTC) - that is intended,
 * the alarm then fires at the correct local wall-clock time.
 *
 * Persistence: JSON file (default AppDataLocation/alarms.json), written
 * atomically (QSaveFile) on every change and loaded on construction.
 *
 * Callback: alarmTriggered(id) fires exactly once per alarm per UTC minute
 * when weekday+time match "now" (checked once per minute, aligned to the clock). The composition
 * root (main.cpp + Main.qml) connects it to the AlarmWidget/SoundService.
 */
class AlarmService : public QObject
{
    Q_OBJECT

public:
    explicit AlarmService(const QString &storagePath = defaultStoragePath(),
                          QObject *parent = nullptr);

    /// Default JSON storage location: <AppDataLocation>/alarms.json
    static QString defaultStoragePath();

    /// Create an alarm from LOCAL weekday+time (DST-aware, system zone).
    /// `soundSource` = audio resource for the alarm (any QUrl: file, qrc:/...,
    /// https://..., empty = built-in beep). Returns the new alarm id, or 0 on invalid
    /// input (weekday not in 0..6, invalid time).
    quint64 addAlarm(int localWeekday, const QTime &localTime, const QString &label,
                     const QString &soundSource = QString());

    /// Overload of addAlarm(): hour/minute instead of a QTime.
    quint64 addAlarm(int localWeekday, int localHour, int localMinute, const QString &label,
                     const QString &soundSource = QString());

    /// Create an alarm for SEVERAL local weekdays: `localDays` is a bit mask
    /// (bit 0 = Monday ... bit 6 = Sunday, 1..127). Each day is converted to UTC
    /// separately (the weekday may shift). Returns the new id or 0 (empty/invalid
    /// mask, invalid time).
    Q_INVOKABLE quint64 addAlarmDays(int localDays, int localHour, int localMinute,
                                     const QString &label, const QString &soundSource = QString());

    /// Change an existing alarm to a set of local weekdays (see addAlarmDays).
    Q_INVOKABLE bool updateAlarmDays(quint64 id, int localDays, int localHour, int localMinute,
                                     const QString &label, const QString &soundSource);

    /// Create an alarm directly in UTC (tests / import). Returns id or 0.
    quint64 addAlarmUtc(int utcWeekday, const QTime &utcTime, const QString &label,
                        const QString &soundSource = QString());
    /// Same with a UTC weekday bit mask (1..127).
    quint64 addAlarmUtcDays(int utcDays, const QTime &utcTime, const QString &label,
                            const QString &soundSource = QString());

    /// Change an existing alarm (LOCAL weekday+time, converted to UTC like
    /// addAlarm, the enabled/armed state is kept). Returns false for unknown
    /// id or invalid input.
    bool updateAlarm(quint64 id, int localWeekday, const QTime &localTime, const QString &label,
                     const QString &soundSource);
    bool updateAlarm(quint64 id, int localWeekday, int localHour, int localMinute,
                     const QString &label, const QString &soundSource);

    Q_INVOKABLE bool removeAlarm(quint64 id);

    /// The user pressed STOP on a ringing alarm. An alarm for ONE weekday is a
    /// one-shot (disarmed, as always), an alarm for several weekdays repeats and
    /// stays armed for its next day. Returns false for an unknown id.
    Q_INVOKABLE bool acknowledge(quint64 id);

    /// Arm/disarm an alarm without deleting it. A disarmed alarm stays stored
    /// (and is shown in alarms()) but never fires. Returns false for unknown id.
    Q_INVOKABLE bool setEnabled(quint64 id, bool enabled);
    bool disarm(quint64 id) { return setEnabled(id, false); }
    bool arm(quint64 id) { return setEnabled(id, true); }

    /// Alarm by id, returns an Alarm with id == 0 when not found.
    Q_INVOKABLE Alarm getAlarm(quint64 id) const;

    /// All stored alarms (armed and disarmed).
    Q_INVOKABLE QList<Alarm> getAlarms() const;

    int alarmCount() const { return int(m_alarms.size()); }

    /// Fire every armed alarm that is due at `nowUtc` (once per alarm per minute).
    /// A minute-aligned timer calls this with the wall clock, tests call it with a fixed time.
    void checkAt(const QDateTime &nowUtc);

signals:
    /// Callback on alarm entry - carries the alarm id. This signal is the ONLY
    /// intended bridge to other services (separation of concerns): connect it
    /// in the composition root (main.cpp/QML), e.g. to SoundService::play()
    /// with the alarm's soundSource - AlarmService itself knows no SoundService.
    void alarmTriggered(quint64 alarmId);
    void alarmsChanged();

private:
    void load();
    bool save() const;
    void scheduleNextTick();
    void onMinuteTick();
    /// Local weekday mask + local time -> UTC weekday mask + UTC time (0 = invalid).
    static int localDaysToUtc(int localDays, const QTime &localTime, QTime &utcTime);
    static QJsonObject toJson(const Alarm &a);
    static Alarm fromJson(const QJsonObject &o, bool &ok);

    QString m_storagePath;
    QList<Alarm> m_alarms;
    quint64 m_nextId = 1;
    QHash<quint64, QDateTime> m_lastFiredMinuteUtc; // dedup: once per alarm per minute
    QTimer m_timer;
    QDateTime m_lastCheckedUtc; // last tick, for catching up after a clock step
};
