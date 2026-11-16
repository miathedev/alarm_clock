// BacklightService.cpp: Panel brightness, day/night schedule and idle blank (implementation).
#include "BacklightService.hpp"

#include <QLoggingCategory>
#include <QTime>

static const QLoggingCategory lc("alarm-clock.backlight", QtInfoMsg);

namespace
{
constexpr int kTickMs = 1000;
constexpr qint64 kNightWakeMs = 30 * 1000; // a touch wakes the night-off screen this long
} // namespace

BacklightService::BacklightService(const QString &devicePath, int idleTimeoutSec, QObject *parent)
    : QObject(parent), m_device(devicePath), m_idleTimeoutSec(idleTimeoutSec)
{
    m_lastActivity.start();
    connect(&m_timer, &QTimer::timeout, this, &BacklightService::recompute);
    m_timer.start(kTickMs);
    recompute();

    qCInfo(lc) << "device:"
               << (m_device.isValid() ? m_device.path()
                                      : QStringLiteral("(none - desktop/dev, opacity only)"))
               << "max_brightness:" << m_device.maxBrightness()
               << "idleTimeout:" << m_idleTimeoutSec << "s"
               << "start level:" << m_percent << "%";
}

qreal BacklightService::dimLevel() const
{
    if (!m_screenOn)
        return 0.0;
    // With a real backlight the hardware does the dimming, dimming the UI
    // opacity as well would make text unreadable. Without one (desktop/dev)
    // the opacity emulates it.
    return m_device.isValid() ? 1.0 : m_percent / 100.0;
}

void BacklightService::setIdleTimeoutSec(int sec)
{
    if (sec == m_idleTimeoutSec)
        return;
    m_idleTimeoutSec = sec;
    m_lastActivity.restart();
    emit idleTimeoutSecChanged();
}

void BacklightService::sleepNow()
{
    m_forcedOff = true;
    recompute();
}

void BacklightService::poke()
{
    m_forcedOff = false;
    m_lastActivity.restart();
    recompute(); // wakes the screen right away if it was off
}

bool BacklightService::wantScreenOff() const
{
    if (m_forcedOff)
        return true;
    const qint64 idleMs = m_lastActivity.elapsed();
    if (m_idleTimeoutSec > 0 && idleMs >= qint64(m_idleTimeoutSec) * 1000)
        return true;
    // Night-off (automatic mode only): dark unless touched recently.
    return m_schedule.nightOff() && m_manualPercent < 0 &&
           m_schedule.isNightAt(QTime::currentTime()) && idleMs >= kNightWakeMs;
}

void BacklightService::recompute()
{
    const bool off = wantScreenOff();
    if (off == !m_screenOn) { // screen state unchanged: only follow level changes
        if (m_screenOn)
            setPercent(scheduledPercent());
        return;
    }
    m_screenOn = !off;
    qCInfo(lc) << (off ? "screen off (idle / night)" : "screen on");
    if (!off)
        setPercent(scheduledPercent());
    emit screenOnChanged();
    emit dimLevelChanged();
    m_device.apply(m_percent, m_screenOn);
}

void BacklightService::changeSchedule(bool changed)
{
    if (!changed)
        return;
    emit scheduleChanged();
    recompute();
}

void BacklightService::setNightOff(bool off)
{
    changeSchedule(m_schedule.setNightOff(off));
}

void BacklightService::setDayPercent(int percent)
{
    changeSchedule(m_schedule.setDayPercent(percent));
}

void BacklightService::setNightPercent(int percent)
{
    changeSchedule(m_schedule.setNightPercent(percent));
}

void BacklightService::setNightStartMinute(int minute)
{
    changeSchedule(m_schedule.setNightStartMinute(minute));
}

void BacklightService::setNightEndMinute(int minute)
{
    changeSchedule(m_schedule.setNightEndMinute(minute));
}

void BacklightService::setManualPercent(int percent)
{
    const int p = percent < 0 ? -1 : qBound(1, percent, 100);
    if (p == m_manualPercent)
        return;
    m_manualPercent = p;
    emit manualPercentChanged();
    recompute(); // live feedback while dragging the slider
}

int BacklightService::scheduledPercent() const
{
    if (m_manualPercent >= 0)
        return m_manualPercent;
    return m_schedule.percentAt(QTime::currentTime());
}

void BacklightService::setPercent(int p)
{
    p = qBound(0, p, 100);
    if (p == m_percent)
        return;
    m_percent = p;
    qCInfo(lc) << "level ->" << p << "%";
    emit percentChanged();
    emit dimLevelChanged();
    m_device.apply(m_percent, m_screenOn);
}
