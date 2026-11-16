// BacklightDevice.cpp: the panel backlight in sysfs (implementation).
#include "BacklightDevice.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QRegularExpression>

static const QLoggingCategory lc("alarm-clock.backlight", QtInfoMsg);

namespace
{
const QStringList kForeignGpu = {QStringLiteral("intel"), QStringLiteral("amd"),
                                 QStringLiteral("nvidia"), QStringLiteral("gpu")};
const QStringList kPanelHints = {QStringLiteral("dsi"), QStringLiteral("panel"),
                                 QStringLiteral("rpi"), QStringLiteral("backlight")};

bool containsAny(const QString &name, const QStringList &needles)
{
    for (const QString &n : needles) {
        if (name.contains(n))
            return true;
    }
    return false;
}

void writeFile(const QString &path, const QByteArray &value)
{
    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(value);
    else
        qCWarning(lc) << "cannot write" << f.fileName() << ":" << f.errorString();
}
} // namespace

BacklightDevice::BacklightDevice(const QString &devicePath) : m_path(devicePath)
{
    if (m_path.isEmpty()) {
        m_path = detect();
    } else if (!QFileInfo::exists(m_path + QStringLiteral("/brightness"))) {
        qCWarning(lc) << "backlight device has no brightness file, ignoring:" << m_path;
        m_path.clear();
    }
    if (m_path.isEmpty())
        return;
    QFile maxFile(m_path + QStringLiteral("/max_brightness"));
    if (maxFile.open(QIODevice::ReadOnly))
        m_max = maxFile.readAll().trimmed().toInt();
}

int BacklightDevice::rawFor(int percent, int maxBrightness)
{
    if (percent <= 0 || maxBrightness <= 0)
        return 0;
    const double perceived = qMin(percent, 100) / 100.0;
    return qBound(1, qRound(maxBrightness * perceived * perceived), maxBrightness);
}

void BacklightDevice::apply(int percent, bool screenOn) const
{
    if (!isValid())
        return;
    // Belt and braces: with the screen off, PWM 0 AND the driver's bl_power
    // (4 = FB_BLANK_POWERDOWN). Waking: power first, then the level.
    const QString power = m_path + QStringLiteral("/bl_power");
    const bool hasPower = QFileInfo::exists(power);
    if (screenOn && hasPower)
        writeFile(power, "0");
    writeFile(m_path + QStringLiteral("/brightness"),
              QByteArray::number(rawFor(screenOn ? percent : 0, m_max)));
    if (!screenOn && hasPower)
        writeFile(power, "4");
}

QString BacklightDevice::detect(const QString &root)
{
    const QDir dir(root);
    QStringList panel;
    for (const QString &name : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString lower = name.toLower();
        if (lower.startsWith(QStringLiteral("acpi")) || containsAny(lower, kForeignGpu))
            continue; // never touch laptop/PC GPU backlights
        panel << name;
    }
    if (panel.isEmpty())
        return {};

    for (const QString &name : panel) { // names that look like a DSI/panel controller
        if (containsAny(name.toLower(), kPanelHints))
            return dir.absoluteFilePath(name);
    }
    static const QRegularExpression i2cName(QStringLiteral("^\\d+-\\d+$")); // like "10-0045"
    for (const QString &name : panel) {
        if (i2cName.match(name).hasMatch())
            return dir.absoluteFilePath(name);
    }
    if (panel.size() == 1)
        return dir.absoluteFilePath(panel.first());

    qCWarning(lc) << "ambiguous backlight devices:" << panel << "- set ALARMCLOCK_BACKLIGHT_DEVICE";
    return {};
}
