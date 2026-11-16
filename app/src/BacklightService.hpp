// BacklightService.hpp: Panel brightness, day/night schedule and idle blank.
#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QTime>
#include <QTimer>

#include "BacklightDevice.hpp"
#include "BacklightSchedule.hpp"

/**
 * Panel backlight + idle blank for the Waveshare 8.8" DSI display (480x1920).
 *
 * Hardware: BacklightDevice writes /sys/class/backlight/<dev>/brightness
 * (perceived percent, see there). The device is auto-detected, override with
 * env ALARMCLOCK_BACKLIGHT_DEVICE (read by AppConfig). The container needs
 * /sys/class/backlight mounted rw (see deploy/kiosk.service).
 *
 * Schedule (local time, all four values settable): dayPercent (default 100 %)
 * outside the night window, nightPercent (default 20 %) from nightStartMinute
 * (default 20:00 = 1200) until nightEndMinute (default 07:00 = 420), the window
 * may wrap past midnight. Recomputed every second.
 *
 * nightOff: during the night window the backlight is completely off, a touch
 * (poke) wakes it for 30 s. Only in automatic mode.
 *
 * Manual override (settings UI): manualPercent >= 0 replaces the schedule
 * (1..100), -1 = automatic schedule.
 *
 * Idle blank: after idleTimeoutSec without poke() the panel goes dark
 * (backlight 0, dimLevel 0), poke() - call it from QML on every touch -
 * wakes it again. Env ALARMCLOCK_IDLE_TIMEOUT_SEC overrides (0 = disabled).
 *
 * On desktop/dev hosts without a panel backlight device, only the QML-side
 * dimLevel (opacity) is driven, hardware writes are skipped.
 */
class BacklightService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int percent READ percent NOTIFY percentChanged)
    Q_PROPERTY(qreal dimLevel READ dimLevel NOTIFY dimLevelChanged)
    Q_PROPERTY(bool screenOn READ screenOn NOTIFY screenOnChanged)
    Q_PROPERTY(int dayPercent READ dayPercent WRITE setDayPercent NOTIFY scheduleChanged)
    Q_PROPERTY(int nightPercent READ nightPercent WRITE setNightPercent NOTIFY scheduleChanged)
    Q_PROPERTY(
        int nightStartMinute READ nightStartMinute WRITE setNightStartMinute NOTIFY scheduleChanged)
    Q_PROPERTY(
        int nightEndMinute READ nightEndMinute WRITE setNightEndMinute NOTIFY scheduleChanged)
    Q_PROPERTY(bool nightOff READ nightOff WRITE setNightOff NOTIFY scheduleChanged)
    Q_PROPERTY(
        int manualPercent READ manualPercent WRITE setManualPercent NOTIFY manualPercentChanged)
    Q_PROPERTY(
        int idleTimeoutSec READ idleTimeoutSec WRITE setIdleTimeoutSec NOTIFY idleTimeoutSecChanged)

public:
    static constexpr int kDefaultIdleTimeoutSec = 300;

    /// `devicePath` empty = auto-detect, `idleTimeoutSec` 0 = never blank.
    explicit BacklightService(const QString &devicePath = QString(),
                              int idleTimeoutSec = kDefaultIdleTimeoutSec,
                              QObject *parent = nullptr);

    int percent() const { return m_percent; }
    qreal dimLevel() const; // 0..1 for QML opacity (0 when screen off)
    bool screenOn() const { return m_screenOn; }
    int idleTimeoutSec() const { return m_idleTimeoutSec; }
    void setIdleTimeoutSec(int sec);

    /// The day/night schedule (read access for tests and the UI).
    const BacklightSchedule &schedule() const { return m_schedule; }
    int dayPercent() const { return m_schedule.dayPercent(); }
    int nightPercent() const { return m_schedule.nightPercent(); }
    int nightStartMinute() const { return m_schedule.nightStartMinute(); }
    int nightEndMinute() const { return m_schedule.nightEndMinute(); }
    bool nightOff() const { return m_schedule.nightOff(); }
    void setDayPercent(int percent);      // 1..100
    void setNightPercent(int percent);    // 1..100
    void setNightStartMinute(int minute); // minutes after midnight, 0..1439
    void setNightEndMinute(int minute);
    void setNightOff(bool off);

    int manualPercent() const { return m_manualPercent; }
    void setManualPercent(int percent); // -1 = schedule, else 1..100

    Q_INVOKABLE void poke(); // user activity (touch) - resets idle timer, wakes screen
    /// Sleep mode: screen off right now (backlight 0) until the next touch/alarm.
    /// Sound keeps playing - only the panel goes dark.
    Q_INVOKABLE void sleepNow();

signals:
    void percentChanged();
    void dimLevelChanged();
    void screenOnChanged();
    void idleTimeoutSecChanged();
    void manualPercentChanged();
    void scheduleChanged();

private slots:
    void recompute(); // 1 s tick: idle blank + schedule

private:
    /// Run a BacklightSchedule setter, then notify and re-evaluate if it changed.
    void changeSchedule(bool changed);
    int scheduledPercent() const; // manual override or time-of-day preset
    void setPercent(int p);       // state + notify + hardware write
    bool wantScreenOff() const;   // idle blank or night-off, derived from the clock

    BacklightDevice m_device; // invalid on desktop/dev hosts
    BacklightSchedule m_schedule;
    bool m_forcedOff = false; // sleepNow(): dark until poke()
    int m_manualPercent = -1; // -1 = follow the schedule
    int m_percent = 100;      // scheduled level while screen is on
    bool m_screenOn = true;
    int m_idleTimeoutSec = kDefaultIdleTimeoutSec;
    QElapsedTimer m_lastActivity;
    QTimer m_timer;
};
