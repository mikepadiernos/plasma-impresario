/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "UiUtils/SettingsSaving.h"

#include <KConfig>
#include <KConfigGroup>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSet>
#include <QStandardPaths>
#include <algorithm>

namespace UiUtils {

namespace SettingsSaving {

namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("UiUtils::SettingsSaving", text);
}

const QChar groupSeparator(0x1d);
const QChar keySeparator(0x1e);

void collect(const KConfigGroup &group, const QString &path, Snapshot &entries)
{
    const QMap<QString, QString> values = group.entryMap();
    for (auto it = values.constBegin(); it != values.constEnd(); ++it)
        entries.insert(path + keySeparator + it.key(), it.value());
    const QStringList children = group.groupList();
    for (const QString &child : children)
        collect(group.group(child), path + groupSeparator + child, entries);
}

std::optional<QString> currentValue(KConfig &config, const QString &entry)
{
    const qsizetype split = entry.lastIndexOf(keySeparator);
    if (split <= 0)
        return std::nullopt;
    const QStringList groups = entry.left(split).split(groupSeparator);
    const QString key = entry.mid(split + 1);
    KConfigGroup group = config.group(groups.first());
    for (qsizetype i = 1; i < groups.size(); ++i)
        group = group.group(groups.at(i));
    if (!group.hasKey(key))
        return std::nullopt;
    return group.readEntry(key, QString());
}

std::optional<QString> valueIn(const Snapshot &snapshot, const QString &entry)
{
    const auto it = snapshot.constFind(entry);
    if (it == snapshot.constEnd())
        return std::nullopt;
    return *it;
}

QString displayName(const QString &entry)
{
    QString name = entry;
    name.replace(groupSeparator, QLatin1Char('/'));
    name.replace(keySeparator, QLatin1Char('/'));
    return name;
}

} // namespace

Failure probe(const QString &fileName)
{
    const QFileInfo info(fileName);
    if (info.exists()) {
        if (info.isDir())
            return Failure::IsFolder;
        return info.isWritable() ? Failure::None : Failure::NotWritable;
    }
    // The nearest folder on the way which exists has to take the missing ones
    QString ancestor = info.absolutePath();
    while (!QFileInfo::exists(ancestor)) {
        const QString parent = QFileInfo(ancestor).absolutePath();
        if (parent == ancestor)
            break;
        ancestor = parent;
    }
    const QFileInfo existing(ancestor);
    if (!existing.isDir())
        return Failure::NoFolder;
    return existing.isWritable() ? Failure::None : Failure::FolderNotWritable;
}

Failure failure(QSettings::Status status, const QString &fileName)
{
    switch (status) {
    case QSettings::NoError:
        return Failure::None;
    case QSettings::FormatError:
        return Failure::Unreadable;
    case QSettings::AccessError:
        break;
    }
    return probe(fileName);
}

Failure failure(bool synced, const QString &fileName)
{
    if (synced)
        return Failure::None;
    const Failure found = probe(fileName);
    return found == Failure::None ? Failure::Unknown : found;
}

QString message(Failure failure, const QString &fileName)
{
    const QString file = QDir::toNativeSeparators(fileName);
    switch (failure) {
    case Failure::None:
        return {};
    case Failure::NotWritable:
        return tr("The settings could not be saved to %1: the file is not writable.").arg(file);
    case Failure::FolderNotWritable:
        return tr("The settings could not be saved to %1: its folder is not writable.").arg(file);
    case Failure::IsFolder:
        return tr("The settings could not be saved to %1: a folder has that name.").arg(file);
    case Failure::NoFolder:
        return tr("The settings could not be saved to %1: its folder cannot be created, because a file has the "
                  "name of a folder on the way.")
            .arg(file);
    case Failure::Unreadable:
        return tr("The settings could not be saved to %1: the file cannot be read as settings, so it was left "
                  "as it is.")
            .arg(file);
    case Failure::Unknown:
        return tr("The settings could not be saved to %1. The disk may be full.").arg(file);
    }
    return {};
}

QString filePath(const KConfig &config)
{
    const QString name = config.name();
    if (QDir::isAbsolutePath(name))
        return name;
    return QStandardPaths::writableLocation(config.locationType()) + QLatin1Char('/') + name;
}

std::optional<Snapshot> snapshot(const QString &fileName)
{
    const QFileInfo info(fileName);
    if (!info.exists())
        return Snapshot();
    if (!info.isFile() || !info.isReadable())
        return std::nullopt;
    const KConfig file(fileName, KConfig::SimpleConfig);
    Snapshot entries;
    const QStringList groups = file.groupList();
    for (const QString &group : groups)
        collect(file.group(group), group, entries);
    return entries;
}

QStringList externalChanges(const Snapshot &before, const Snapshot &now, KConfig &current)
{
    QSet<QString> entries;
    for (auto it = before.constBegin(); it != before.constEnd(); ++it)
        entries.insert(it.key());
    for (auto it = now.constBegin(); it != now.constEnd(); ++it)
        entries.insert(it.key());
    QStringList changed;
    for (const QString &entry : std::as_const(entries)) {
        const std::optional<QString> saved = valueIn(now, entry);
        if (valueIn(before, entry) == saved)
            continue;
        // This process holds the value already, as it wrote it itself
        if (currentValue(current, entry) == saved)
            continue;
        changed << displayName(entry);
    }
    std::sort(changed.begin(), changed.end());
    return changed;
}

}

}
