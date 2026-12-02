/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QMap>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <optional>

class KConfig;

namespace UiUtils {

/** @short Whether the settings dialog could save its files, and whether they changed outside it

The dialog writes the application's KConfig file and the profile's QSettings files. Neither says why writing failed,
so the file system is asked instead; the result names the file in a message which the dialog keeps shown.

While the dialog is open, another Plasma Impresario window or a text editor may change the KConfig file. A
snapshot of the file taken when the dialog opened, or last saved or reloaded, is compared with the file as it is
now; a value which this process holds already, because it wrote that value itself, is not an outside change.
*/
namespace SettingsSaving {

enum class Failure {
    None,
    /** The file exists and may not be written */
    NotWritable,
    /** The file does not exist, and its folder may not be written */
    FolderNotWritable,
    /** A folder has the name of the file */
    IsFolder,
    /** The folder of the file cannot be made, as a file has the name of one of the folders on the way */
    NoFolder,
    /** The file is not in a format which can be read, so it is not replaced */
    Unreadable,
    /** Writing failed for a reason which the file system does not tell, such as a full disk */
    Unknown,
};

/** @short Why @arg fileName cannot be written as things are now, or Failure::None when nothing stops it */
Failure probe(const QString &fileName);

/** @short Why QSettings, whose status() is @arg status after sync(), did not save @arg fileName

QSettings keeps the first error it met, also after a later sync() succeeded, so an access error counts only
while probe() still finds a reason.
*/
Failure failure(QSettings::Status status, const QString &fileName);

/** @short Why KConfig::sync(), which returned @arg synced, did not save @arg fileName */
Failure failure(bool synced, const QString &fileName);

/** @short A sentence which says that the settings could not be saved to @arg fileName and why; empty for None */
QString message(Failure failure, const QString &fileName);

/** @short The file which @arg config writes, such as ~/.config/plasma-impresariorc */
QString filePath(const KConfig &config);

/** @short The entries of a KConfig file, by group path and key */
using Snapshot = QMap<QString, QString>;

/** @short The entries of the KConfig file @arg fileName, read anew; empty when it does not exist, and nothing when
 * it is not a file which can be read, such as a folder */
std::optional<Snapshot> snapshot(const QString &fileName);

/** @short The entries, as Group/Key, whose values differ between @arg before and @arg now other than to the value
 * @arg current holds, which this process wrote itself; sorted */
QStringList externalChanges(const Snapshot &before, const Snapshot &now, KConfig &current);

}

}
