// TimeService.cpp: Current time and NTP trust flag (implementation).
#include "TimeService.hpp"

#include <QDateTime>
#include <QFileInfo>
#include <QLocale>

TimeService::TimeService(QObject *parent) : QObject(parent)
{
    m_clockTimer.setSingleShot(true);
    m_clockTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_clockTimer, &QTimer::timeout, this, &TimeService::tickClock);
    connect(&m_trustTimer, &QTimer::timeout, this, &TimeService::checkTrust);

    // The synchronized flag appears in this directory: react to it right away.
    // The slow timer is only the safety net (directory missing at start, no inotify).
    m_watchDir = QFileInfo(QLatin1String(kSynchronizedFile)).absolutePath();
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &TimeService::checkTrust);
    m_trustTimer.start(30000);

    checkTrust();
    tickClock();
}

QString TimeService::time() const
{
    return QDateTime::currentDateTime().time().toString(QStringLiteral("hh:mm"));
}

QString TimeService::date() const
{
    return QLocale::system().toString(QDateTime::currentDateTime().date(),
                                      QStringLiteral("dddd, d. MMMM yyyy"));
}

bool TimeService::verified() const
{
    return m_verified;
}

void TimeService::checkTrust()
{
    if (!m_watcher.directories().contains(m_watchDir))
        m_watcher.addPath(m_watchDir); // fails silently while the directory does not exist

    // NTP trust: flips to verified after the first successful sync since boot.
    const bool verified = QFileInfo::exists(QLatin1String(kSynchronizedFile));
    if (verified != m_verified) {
        m_verified = verified;
        emit verifiedChanged();
        tickClock(); // NTP may just have stepped the clock
    }
}

void TimeService::tickClock()
{
    // Emit only on actual change - QML rebinds on every emission otherwise.
    const QString timeString = time();
    if (timeString != m_lastTime) {
        m_lastTime = timeString;
        emit timeChanged();
    }
    const QString dateString = date();
    if (dateString != m_lastDate) {
        m_lastDate = dateString;
        emit dateChanged();
    }

    // Next wake-up at the start of the next minute (the face shows hh:mm only).
    const QTime now = QDateTime::currentDateTime().time();
    m_clockTimer.start(60000 - (now.second() * 1000 + now.msec()) + 50);
}
