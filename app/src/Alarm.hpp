// Alarm.hpp: Alarm data type.
#pragma once

#include <QMetaType>
#include <QString>
#include <QTime>

/**
 * One stored alarm.
 *
 * Q_GADGET (not just a plain struct) so QML can use it as a value type:
 * AlarmService::getAlarm()/getAlarms() arrive in QML as objects with these
 * properties (alarmList model, AlarmWidget, ...).
 *
 * Weekdays and time are ALWAYS stored in UTC (see AlarmService). Weekday
 * encoding everywhere in this project: 0 = Monday ... 6 = Sunday
 * (= QDate::dayOfWeek() - 1). An alarm fires on a SET of weekdays: weekdaysUtc
 * is a bit mask, bit n = weekday n (Mon = 1, Tue = 2, ... Sun = 64, 127 = daily).
 */
struct Alarm
{
    Q_GADGET
    Q_PROPERTY(quint64 id MEMBER id)
    Q_PROPERTY(int weekdaysUtc MEMBER weekdaysUtc)
    Q_PROPERTY(QTime timeUtc MEMBER timeUtc)
    Q_PROPERTY(QString label MEMBER label)
    Q_PROPERTY(bool enabled MEMBER enabled)
    Q_PROPERTY(QString soundSource MEMBER soundSource)

public:
    quint64 id = 0;      // 0 = invalid / "not found"
    int weekdaysUtc = 0; // bit mask of UTC weekdays (bit 0 = Monday ... bit 6 = Sunday)
    QTime timeUtc;       // UTC time of day, minute resolution
    QString label;       // free text, e.g. "Sport"
    bool enabled = true; // false = disarmed (stored, but never fires)
    // Audio resource played when the alarm fires (played by SoundService -
    // the services are NOT coupled, see AlarmService::alarmTriggered).
    // Any QUrl works: local path / file://..., "qrc:/sounds/...", or "https://..."
    // (internet radio). Empty = silent alarm.
    QString soundSource;
};

Q_DECLARE_METATYPE(Alarm)
