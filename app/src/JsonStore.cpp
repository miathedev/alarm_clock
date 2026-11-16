// JsonStore.cpp: read and write one JSON document file (implementation).
#include "JsonStore.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QLoggingCategory>
#include <QSaveFile>

namespace JsonStore
{
static const QLoggingCategory lc("alarm-clock.store", QtInfoMsg);

QJsonObject read(const QString &path, bool *existed)
{
    if (existed) {
        (*existed) = false;
    }
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    if (existed) {
        (*existed) = true;
    }
    const QByteArray raw = f.readAll();
    f.close();

    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(raw, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        const QString bak = path + QStringLiteral(".bak");
        QFile::remove(bak);
        QFile::rename(path, bak);
        qCWarning(lc) << "corrupt file" << path << "moved to" << bak;
        return {};
    }
    return doc.object();
}

bool write(const QString &path, const QJsonObject &root)
{
    // QSaveFile does NOT create parent directories.
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        qCWarning(lc) << "cannot write" << path << f.errorString();
        return false;
    }
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return f.commit();
}
} // namespace JsonStore
