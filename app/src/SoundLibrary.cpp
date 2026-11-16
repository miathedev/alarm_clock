// SoundLibrary.cpp: List of rain sound files (implementation).
#include "SoundLibrary.hpp"

#include <QCollator>
#include <QDir>
#include <QFileInfo>
#include <QSet>
#include <QUrl>
#include <QVariantMap>

SoundLibrary::SoundLibrary(const QStringList &folders, QObject *parent)
    : QObject(parent), m_folders(folders)
{
    refresh();
}

QString SoundLibrary::displayName(const QString &fileName)
{
    QString n = QFileInfo(fileName).completeBaseName();
    n.replace(QLatin1Char('-'), QLatin1Char(' ')).replace(QLatin1Char('_'), QLatin1Char(' '));
    n = n.trimmed();
    // Bundled recordings have German file names, the UI is English.
    static const QList<QPair<QString, QString>> bundled = {
        {QStringLiteral("regennacht"), QStringLiteral("Rainy night")},
        {QStringLiteral("gewitter"), QStringLiteral("Thunderstorm")},
        {QStringLiteral("regen"), QStringLiteral("Rain")}};
    for (const auto &[german, english] : bundled) {
        if (n.startsWith(german, Qt::CaseInsensitive) &&
            (n.size() == german.size() || n.at(german.size()) == QLatin1Char(' '))) {
            n = english + n.mid(german.size());
            break;
        }
    }
    if (!n.isEmpty())
        n[0] = n[0].toUpper();
    return n;
}

void SoundLibrary::refresh()
{
    static const QStringList filters = {QStringLiteral("*.ogg"),  QStringLiteral("*.opus"),
                                        QStringLiteral("*.mp3"),  QStringLiteral("*.wav"),
                                        QStringLiteral("*.flac"), QStringLiteral("*.m4a")};
    // Fixed locale: the numeric ordering must not depend on the LANG of the device or CI.
    QCollator collator{QLocale(QLocale::English)};
    collator.setNumericMode(true); // "regen-2" before "regen-10"
    collator.setCaseSensitivity(Qt::CaseInsensitive);

    QSet<QString> seen;
    QList<QFileInfo> found;
    for (const QString &folder : std::as_const(m_folders)) {
        const QFileInfoList files =
            QDir(folder).entryInfoList(filters, QDir::Files | QDir::Readable);
        for (const QFileInfo &fi : files) {
            if (seen.contains(fi.fileName()))
                continue;
            seen.insert(fi.fileName());
            found.append(fi);
        }
    }
    std::sort(found.begin(), found.end(), [&](const QFileInfo &a, const QFileInfo &b) {
        return collator.compare(a.fileName(), b.fileName()) < 0;
    });

    QVariantList list;
    for (const QFileInfo &fi : std::as_const(found)) {
        list.append(QVariantMap{
            {QStringLiteral("name"), displayName(fi.fileName())},
            {QStringLiteral("file"), fi.fileName()},
            {QStringLiteral("url"), QUrl::fromLocalFile(fi.absoluteFilePath()).toString()}});
    }
    if (list == m_sounds)
        return;
    m_sounds = list;
    emit soundsChanged();
}
