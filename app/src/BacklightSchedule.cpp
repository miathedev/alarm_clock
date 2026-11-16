// BacklightSchedule.cpp: day/night brightness schedule (implementation).
#include "BacklightSchedule.hpp"

bool BacklightSchedule::isNightAt(const QTime &t) const
{
    const int m = t.hour() * 60 + t.minute();
    if (m_nightStart == m_nightEnd)
        return false; // empty window: always day
    if (m_nightStart < m_nightEnd)
        return m >= m_nightStart && m < m_nightEnd;
    return m >= m_nightStart || m < m_nightEnd; // wraps past midnight
}
