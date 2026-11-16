// ScreenshotTrigger.hpp: debug aid that saves the window as PNG on request.
#pragma once

#include <QObject>
#include <QString>
#include <QTimer>

class QQuickWindow;

/**
 * EGLFS has no framebuffer to grab, so the app can do it itself: when the file
 * <dir>/shot.trigger appears, the window is saved to <dir>/shot.png and the
 * trigger file is removed. Only created when ALARMCLOCK_SHOT_DIR is set.
 */
class ScreenshotTrigger : public QObject
{
    Q_OBJECT

public:
    ScreenshotTrigger(QQuickWindow *window, const QString &dir, QObject *parent = nullptr);

private:
    void check();

    QQuickWindow *m_window = nullptr;
    QString m_dir;
    QTimer m_timer;
};
