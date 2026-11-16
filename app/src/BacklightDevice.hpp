// BacklightDevice.hpp: the panel backlight in sysfs (find, read max, write level).
#pragma once

#include <QString>

/**
 * One /sys/class/backlight/<dev> directory. isValid() is false on desktop and
 * dev hosts (no panel backlight): apply() is then a no-op, so the rest of the
 * app does not care whether hardware exists.
 *
 * Levels are PERCEIVED brightness: the raw PWM value is max * (p/100)^2
 * (rawFor()), so 1 to 10 % are genuinely dark. With the screen off the
 * brightness is 0 and the driver's bl_power is set to powerdown as well.
 */
class BacklightDevice
{
public:
    /// `devicePath` empty or unusable: auto-detect a panel backlight.
    explicit BacklightDevice(const QString &devicePath = QString());

    bool isValid() const { return !m_path.isEmpty() && m_max > 0; }
    QString path() const { return m_path; }
    int maxBrightness() const { return m_max; }

    /// Write the level (percent 1..100) or, with screenOn == false, switch off.
    void apply(int percent, bool screenOn) const;

    /// Raw PWM value for a perceived `percent`, 0 only for percent <= 0.
    static int rawFor(int percent, int maxBrightness);

    /// Auto-detect below `root`, panel/DSI controllers only (laptop GPU
    /// backlights such as acpi_video or intel_backlight are ignored).
    static QString detect(const QString &root = QStringLiteral("/sys/class/backlight"));

private:
    QString m_path;
    int m_max = 0;
};
