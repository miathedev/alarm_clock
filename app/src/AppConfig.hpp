// AppConfig.hpp: where the app keeps its data (env overrides and container paths).
#pragma once

#include <QString>
#include <QStringList>
#include <QUrl>

/**
 * All environment variables and well-known paths in one place, read by main.cpp
 * and handed to the services. Order everywhere: environment override, then the
 * container volume (/data on the Pi), then a Qt default.
 *
 *   ALARMCLOCK_ALARM_STORAGE   alarms.json path
 *   ALARMCLOCK_LAYOUT_STORAGE  layout.json path
 *   ALARMCLOCK_SOUND_FOLDER    start folder of the sound picker
 *   ALARMCLOCK_RAIN_DIR        extra rain sound folder (searched first)
 *   ALARMCLOCK_RSS_URL         feed of the RSS widget
 *   ALARMCLOCK_BACKLIGHT_DEVICE  /sys/class/backlight/<dev>, default auto-detect
 *   ALARMCLOCK_IDLE_TIMEOUT_SEC  seconds until the screen blanks, 0 = never
 */
namespace AppConfig
{
/// Is the container data volume mounted?
bool hasDataVolume();

QString alarmStoragePath();
QString layoutStoragePath();
QString soundFolder();
QStringList rainSoundFolders();
QUrl rssUrl();
QString backlightDevice();
int idleTimeoutSec();
} // namespace AppConfig
