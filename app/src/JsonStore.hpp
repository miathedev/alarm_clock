// JsonStore.hpp: read and write one JSON document file (atomic, with corrupt-file backup).
#pragma once

#include <QJsonObject>
#include <QString>

/**
 * Persistence helper shared by AlarmService and LayoutService.
 *
 * read():  a missing file is a normal fresh start (empty object, *existed =
 *          false). A file that is not a JSON object is moved to "<path>.bak"
 *          so the next write() cannot silently destroy it.
 * write(): creates the parent directory and replaces the file atomically.
 */
namespace JsonStore
{
QJsonObject read(const QString &path, bool *existed = nullptr);
bool write(const QString &path, const QJsonObject &root);
} // namespace JsonStore
