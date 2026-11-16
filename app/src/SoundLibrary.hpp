// SoundLibrary.hpp: List of rain sound files.
#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>

/**
 * Audio files found in a list of folders (rain sounds shipped with the image
 * plus the user's own files). QML reads `sounds`: a list of
 * { name, file, url } - `name` is the display name (file name without
 * extension, `-`/`_` -> space, first letter upper case), `file` the bare file
 * name (stable id for the settings), `url` a file:// URL for SoundService.
 *
 * Earlier folders win when the same file name exists twice, so a file in the
 * user folder can replace a bundled one. Sorted by file name (natural order).
 */
class SoundLibrary : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList sounds READ sounds NOTIFY soundsChanged)

public:
    explicit SoundLibrary(const QStringList &folders, QObject *parent = nullptr);

    QVariantList sounds() const { return m_sounds; }

    /// Re-scan the folders (e.g. after copying files onto the device).
    Q_INVOKABLE void refresh();

    static QString displayName(const QString &fileName);

signals:
    void soundsChanged();

private:
    QStringList m_folders;
    QVariantList m_sounds;
};
