/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

#include "Nextcloud/Account.h"
#include "UiUtils/FolderColors.h"
#include "UiUtils/Keymap.h"
#include "UiUtils/MailTabs.h"
#include "UiUtils/SettingsSchema.h"
#include "UiUtils/Theme.h"
#include "UiUtils/ThemeProfiles.h"
#include "UiUtils/Workspaces.h"

class KConfigBase;
class QSettings;

namespace UiUtils {

/** @short Where the settings of UiUtils::SettingsSchema are kept

Application values are in the application's KConfig file, an entry per setting in the group named by the key, such
as AutoMarkRead in group Reading. Settings which predate KConfig were kept in the profile's QSettings under the
definition's legacyKey; migrateProfile() copies them to KConfig once, and they are neither read nor written there
afterwards.

Account and folder values are in group Overrides, a subgroup per account and in it a numbered subgroup per folder
which names its folder in entry Name; folder names are not used as group names, as they may contain any character.
*/
namespace SettingsStore {

using SettingsSchema::Values;

/** @short The version of the profile migration that migrateProfile() performs */
constexpr int profileMigrationVersion = 1;

/** @short Copy the preferences which predate KConfig from @arg profile to @arg config, once

Each definition with a legacyKey whose value is set in @arg profile and not yet in @arg config is copied, so a value
already in KConfig always wins. The profile's entries are left in place for older versions. The migration is recorded
as entry ProfilePreferences of group Migrations; once it is recorded, later calls do nothing, so a setting reset to
its default does not come back from the profile. Returns the keys which were copied.
*/
QStringList migrateProfile(KConfigBase &config, const QSettings &profile);
/** @short The version of the profile migration recorded in @arg config, or 0 */
int profileMigration(const KConfigBase &config);

/** @short The application value of @arg key, or an invalid QVariant when it is not set */
QVariant application(const KConfigBase &config, const QString &key);
/** @short Store @arg value as the application value of @arg key; an invalid value removes it */
void setApplication(KConfigBase &config, const QString &key, const QVariant &value);
Values applicationValues(const KConfigBase &config);

/** @short The value of @arg key in the application's configuration, plasma-impresariorc, or its default

For code without a KConfig of its own, such as the IMAP library.
*/
QVariant appValue(const QString &key);
/** @short Store @arg value as the application value of @arg key in plasma-impresariorc */
void setAppValue(const QString &key, const QVariant &value);

Values accountValues(const KConfigBase &config, const QString &accountId);
/** @short Store @arg value for @arg accountId; an invalid value removes the override */
void setAccountValue(KConfigBase &config, const QString &accountId, const QString &key, const QVariant &value);

Values folderValues(const KConfigBase &config, const QString &accountId, const QString &folder);
void setFolderValue(
    KConfigBase &config, const QString &accountId, const QString &folder, const QString &key, const QVariant &value);
/** @short Folders of @arg accountId with settings of their own, sorted */
QStringList folders(const KConfigBase &config, const QString &accountId);

/** @short How many accounts, and folders of those accounts, replace a setting with one of their own */
struct OverrideCounts {
    int accounts = 0;
    int folders = 0;

    bool isEmpty() const
    {
        return accounts == 0 && folders == 0;
    }
    bool operator==(const OverrideCounts &other) const = default;
};
/** @short How many of @arg accountIds, and of their folders, set any of @arg keys themselves

Accounts which are not listed, such as ones removed while their overrides were kept, are not counted.
*/
OverrideCounts overrideCounts(const KConfigBase &config, const QStringList &accountIds, const QStringList &keys);

/** @short Forget the overrides and colours of @arg accountId, and of its folders */
void removeAccount(KConfigBase &config, const QString &accountId);
/** @short Move the overrides and colours of @arg from, and of its subfolders, to @arg to */
void renameFolder(
    KConfigBase &config, const QString &accountId, const QString &from, const QString &to, QChar separator);

/** @short Every layer of the settings for @arg folder of @arg accountId; empty strings leave layers out */
SettingsSchema::Layers layers(const KConfigBase &config, const QString &accountId, const QString &folder);
/** @short The value of @arg key for @arg folder of @arg accountId */
QVariant value(
    const KConfigBase &config, const QString &key, const QString &accountId = {}, const QString &folder = {});

QList<Workspaces::Workspace> workspaces(const KConfigBase &config);
void setWorkspaces(KConfigBase &config, const QList<Workspaces::Workspace> &workspaces);

/** @short The Nextcloud accounts connected in the settings, in group Nextcloud, without their app passwords

Accounts from KDE Online Accounts are not stored; they are found again at each start.
*/
QList<Nextcloud::Account> nextcloudAccounts(const KConfigBase &config);
void setNextcloudAccounts(KConfigBase &config, const QList<Nextcloud::Account> &accounts);

/** @short The bindings of every Vim command, defaults included */
Keymap::Bindings bindings(const KConfigBase &config);
void setBindings(KConfigBase &config, const Keymap::Bindings &bindings);
/** @short Vim mode's settings and bindings, as exported to Plasma Opus */
Keymap::Profile keymapProfile(const KConfigBase &config);
/** @short Use the settings and shared bindings of @arg profile, keeping the current ones to be restored */
void importKeymap(KConfigBase &config, const Keymap::Profile &profile);
/** @short Import the keymap @arg json of this application or Plasma Opus when it changes something

Settings a Plasma Opus keymap leaves out keep their values. Returns whether the settings changed; @arg error is set
when @arg json is not a keymap.
*/
bool followKeymap(KConfigBase &config, const QByteArray &json, QString *error = nullptr);
/** @short Whether settings replaced by the last import can be restored */
bool canRestoreKeymap(const KConfigBase &config);
/** @short Go back to the settings from before the last import; false when there are none */
bool restoreKeymap(KConfigBase &config);
/** @short The profile file whose changes are followed, or empty when none is */
QString followedProfile(const KConfigBase &config);
void setFollowedProfile(KConfigBase &config, const QString &path);

/** @short The stored global appearance options of group Theme; invalid entries are left out */
Theme::Values theme(const KConfigBase &config);
/** @short Store @arg values; options at their defaults are removed, so that they keep following Plasma */
void setTheme(KConfigBase &config, const Theme::Values &values);
/** @short The saved theme profiles; unreadable ones are skipped and described in @arg problems */
QList<ThemeProfiles::Profile> themeProfiles(const KConfigBase &config, QStringList *problems = nullptr);
void setThemeProfiles(KConfigBase &config, const QList<ThemeProfiles::Profile> &profiles);
/** @short The theme profile file whose changes are followed, such as one exported by Plasma Opus, or empty */
QString followedTheme(const KConfigBase &config);
void setFollowedTheme(KConfigBase &config, const QString &path);

/** @short Account colours, folder colours and the folder colour rules of the Theme group */
FolderColors::Colors folderColors(const KConfigBase &config);
/** @short Set the colour of @arg accountId; an invalid colour removes it */
void setAccountColor(KConfigBase &config, const QString &accountId, const QColor &color);
/** @short Set the colour of @arg folder of @arg accountId; an invalid colour removes it */
void setFolderColor(KConfigBase &config, const QString &accountId, const QString &folder, const QColor &color);

/** @short The tabs saved in @arg state, the application's state file */
MailTabs::Session tabs(const KConfigBase &state);
void setTabs(KConfigBase &state, const MailTabs::Session &session);

/** @short Forget the search settings, so that their defaults apply again; the history and the index are kept */
void resetSearch(KConfigBase &config);

}

}
