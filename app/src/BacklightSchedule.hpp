// BacklightSchedule.hpp: day/night brightness schedule (pure logic, no hardware).
#pragma once

#include <QTime>

/**
 * Brightness the clock wants at a given time of day: dayPercent outside the
 * night window, nightPercent inside it. The window runs from nightStartMinute
 * to nightEndMinute (minutes after midnight) and may wrap past midnight. An
 * empty window (start == end) means always day.
 *
 * Setters clamp (percent 1..100, minutes 0..1439) and return true when the
 * value changed.
 */
class BacklightSchedule
{
public:
    int dayPercent() const { return m_dayPercent; }
    int nightPercent() const { return m_nightPercent; }
    int nightStartMinute() const { return m_nightStart; }
    int nightEndMinute() const { return m_nightEnd; }
    bool nightOff() const { return m_nightOff; }

    bool setDayPercent(int percent) { return assign(m_dayPercent, qBound(1, percent, 100)); }
    bool setNightPercent(int percent) { return assign(m_nightPercent, qBound(1, percent, 100)); }
    bool setNightStartMinute(int minute) { return assign(m_nightStart, qBound(0, minute, 1439)); }
    bool setNightEndMinute(int minute) { return assign(m_nightEnd, qBound(0, minute, 1439)); }
    /// While in the night window the backlight is completely off.
    bool setNightOff(bool off) { return assign(m_nightOff, off); }

    bool isNightAt(const QTime &t) const;
    int percentAt(const QTime &t) const { return isNightAt(t) ? m_nightPercent : m_dayPercent; }

private:
    template <typename T> static bool assign(T &field, T value)
    {
        if (field == value)
            return false;
        field = value;
        return true;
    }

    int m_dayPercent = 100;
    int m_nightPercent = 20;
    int m_nightStart = 20 * 60; // 20:00
    int m_nightEnd = 7 * 60;    // 07:00
    bool m_nightOff = false;
};
