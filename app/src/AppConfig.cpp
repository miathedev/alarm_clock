// AppConfig.cpp: where the app keeps its data (implementation).
#include "AppConfig.hpp"

#include "AlarmService.hpp"
#include "BacklightService.hpp"
#include "LayoutService.hpp"

#include <QFileInfo>
#include <QStandardPaths>

namespace
{
const QString kDataDir = QStringLiteral("/data");

QString fromEnv(const char *name)
{
    return qEnvironmentVariable(name);
}

// env override > <data volume>/<file> > fallback
QString storagePath(const char *envName, const QString &fileName, const QString &fallback)
{
    const QString env = fromEnv(envName);
    if (!env.isEmpty())
        return env;
    if (AppConfig::hasDataVolume())
        return kDataDir + QLatin1Char('/') + fileName;
    return fallback;
}
} // namespace

namespace AppConfig
{
bool hasDataVolume()
{
    return QFileInfo::exists(kDataDir);
}

QString alarmStoragePath()
{
    return storagePath("ALARMCLOCK_ALARM_STORAGE", QStringLiteral("alarms.json"),
                       AlarmService::defaultStoragePath());
}

QString layoutStoragePath()
{
    return storagePath("ALARMCLOCK_LAYOUT_STORAGE", QStringLiteral("layout.json"),
                       LayoutService::defaultStoragePath());
}

QString soundFolder()
{
    const QString env = fromEnv("ALARMCLOCK_SOUND_FOLDER");
    if (!env.isEmpty())
        return env;
    const QString onVolume = kDataDir + QStringLiteral("/sounds");
    if (QFileInfo::exists(onVolume))
        return onVolume;
    const QString music = QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
    return music.isEmpty() ? onVolume : music;
}

// First folder wins on equal file names: env > user files > bundled > source tree (dev).
QStringList rainSoundFolders()
{
    QStringList dirs;
    const QString env = fromEnv("ALARMCLOCK_RAIN_DIR");
    if (!env.isEmpty())
        dirs << env;
    dirs << kDataDir + QStringLiteral("/rain") << QStringLiteral("/usr/share/alarm-clock/rain");
#ifdef ALARMCLOCK_SOURCE_RAIN_DIR
    dirs << QStringLiteral(ALARMCLOCK_SOURCE_RAIN_DIR);
#endif
    return dirs;
}

QUrl rssUrl()
{
    return QUrl(qEnvironmentVariable("ALARMCLOCK_RSS_URL",
                                     QStringLiteral("https://www.tagesschau.de/index~rss2.xml")));
}

QString backlightDevice()
{
    return fromEnv("ALARMCLOCK_BACKLIGHT_DEVICE");
}

int idleTimeoutSec()
{
    bool ok = false;
    const int sec = fromEnv("ALARMCLOCK_IDLE_TIMEOUT_SEC").toInt(&ok);
    return ok ? sec : BacklightService::kDefaultIdleTimeoutSec;
}
} // namespace AppConfig
