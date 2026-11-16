// ScreenshotTrigger.cpp: debug aid that saves the window as PNG on request.
#include "ScreenshotTrigger.hpp"

#include <QFile>
#include <QImage>
#include <QQuickWindow>

namespace
{
constexpr int kPollMs = 1000;
}

ScreenshotTrigger::ScreenshotTrigger(QQuickWindow *window, const QString &dir, QObject *parent)
    : QObject(parent), m_window(window), m_dir(dir)
{
    connect(&m_timer, &QTimer::timeout, this, &ScreenshotTrigger::check);
    m_timer.start(kPollMs);
}

void ScreenshotTrigger::check()
{
    const QString trigger = m_dir + QStringLiteral("/shot.trigger");
    if (!QFile::exists(trigger))
        return;
    QFile::remove(trigger);
    m_window->grabWindow().save(m_dir + QStringLiteral("/shot.png"));
}
