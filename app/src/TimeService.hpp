// TimeService.hpp: Current time and NTP trust flag.
#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QString>
#include <QTimer>

/**
 * Provides time/date to QML and tracks whether the system clock is *trusted*.
 *
 * Time trust: the Raspberry Pi 3B has no battery-backed RTC. After a power
 * loss without network, the Pi boots with fake-hwclock's last saved time,
 * which may be wrong by hours. systemd-timesyncd creates the file
 * /run/systemd/timesync/synchronized on its first successful NTP sync -
 * until that file exists after boot, the shown time is an unverified
 * approximation and the UI must show the "TIME NOT VERIFIED" banner
 * instead of silently pretending to be correct.
 */
class TimeService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString time READ time NOTIFY timeChanged)
    Q_PROPERTY(QString date READ date NOTIFY dateChanged)
    Q_PROPERTY(bool verified READ verified NOTIFY verifiedChanged)

public:
    explicit TimeService(QObject *parent = nullptr);

    QString time() const; // "hh:mm"
    QString date() const; // "dddd, d. MMMM yyyy" (system locale)
    bool verified() const;

signals:
    void timeChanged();
    void dateChanged();
    void verifiedChanged();

private slots:
    void checkTrust();
    void tickClock();

private:
    static constexpr const char *kSynchronizedFile = "/run/systemd/timesync/synchronized";

    bool m_verified = false;
    QString m_lastTime;  // emit timeChanged() only when the string changes
    QString m_lastDate;  // emit dateChanged() only when the string changes
    QTimer m_clockTimer; // wakes at every full minute for the clock face
    QTimer m_trustTimer; // safety net for the NTP trust flag
    QFileSystemWatcher m_watcher;
    QString m_watchDir;
};
