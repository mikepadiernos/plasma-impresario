# Settings reference

**[Documentation hub](../README.md)** · **[Roadmap](../ROADMAP.md)** ·
**[Pending tasks](../TODO.md)** · **[Caveats](../CAVEATS.md)** ·
**[Settings refinements](../refinements/07-settings-and-notifications.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

Every setting of Plasma Impresario, with its default, where it is stored, the
layers at which it can be set, when a change is applied and whether it waits
for a restart or a reconnection. The settings dialog's groups give the order.
Written for
[#553](https://github.com/mikepadiernos/plasma-impresario/issues/553) of
[M13.08](../ROADMAP.md#m13-refinements); the move of the older profile
preferences to KConfig is
[#554](https://github.com/mikepadiernos/plasma-impresario/issues/554).

![Issue #553](https://img.shields.io/badge/Issue-%23553-0969da)
![Issue #554](https://img.shields.io/badge/Issue-%23554-0969da)
![Schema: UiUtils::SettingsSchema](https://img.shields.io/badge/Schema-UiUtils%3A%3ASettingsSchema-1f883d)
![Checked by test_SettingsReference](https://img.shields.io/badge/Checked_by-test__SettingsReference-8250df)

> [!IMPORTANT]
>
> The tables follow the code, not the other way round. Defaults, keys, scopes,
> apply modes and activations come from `src/UiUtils/SettingsSchema.cpp`, and
> the Themes rows from the option list in `src/UiUtils/Theme.cpp`.
> `test_SettingsReference` reads this page and fails when a row is missing or
> differs from the code, so change both together.

## Contents

- [Searching the settings](#searching-the-settings)
- [Long lists of choices](#long-lists-of-choices)
- [How to read the tables](#how-to-read-the-tables)
- [Applying and cancelling](#applying-and-cancelling)
- [Where settings are stored](#where-settings-are-stored)
- [Migration from the profile](#migration-from-the-profile)
- [General](#general)
- [Accounts](#accounts)
- [Appearance](#appearance)
- [Themes](#themes)
- [Reading](#reading)
- [Composition](#composition)
- [Privacy](#privacy)
- [Notifications](#notifications)
- [Search](#search)
- [Integrations](#integrations)
- [Workspaces](#workspaces)
- [Keyboard](#keyboard)
- [Account connection settings](#account-connection-settings)

## Searching the settings

The field above the list of groups finds an option by its own words, not only
by the name of its group. Typing "vim" leaves Keyboard in the list, "unread"
every group with an option about unread mail. Each group is matched against
its title and the text of the options it shows: labels, buttons and check
boxes, section titles, the choices of drop-down lists and the hints in empty
fields. Options hidden on that page are not searched. The search ignores case,
accents, keyboard accelerators and punctuation, so "resume" finds "Résumé"; a
search of several words lists the groups that contain all of them. Groups that
do not match are hidden, and the first match is opened when the open group is
hidden. When nothing matches, a note under the field says "No settings match"
with the words searched; clearing the field shows every group again.

The field replaces the one built into KDE's page view, which matched only
labels, buttons and choices, without accents or a note. The matching itself is
`UiUtils::SettingsSearch`. Account Settings has no search: its tabs are those
of a single account.

## Long lists of choices

A drop-down list with more than ten choices can be narrowed by typing any part
of a name, ignoring case; the list shows only the choices that contain the text.
Shorter lists work as before and show no filter. A typed name that matches no
choice goes back to the choice shown before when Return is pressed or the box is
left, so the setting never keeps text that is not a choice. Folder names are
kept once an account has reported them, so a long list of accounts or folders
does not slow the dialog down when the account changes.

## How to read the tables

| Column       | Meaning                                                                                                                                                                                                                                                                                                                                                          |
| ------------ | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Setting      | What the option is called, close to its label in the dialog. Ranges of numbers are in brackets.                                                                                                                                                                                                                                                                  |
| Key          | The schema key. For settings in KConfig it is also the place: `Reading/AutoMarkRead` is entry `AutoMarkRead` in group `[Reading]`.                                                                                                                                                                                                                               |
| Scope        | Where it can be set. **Application** only, or also per **account** and per **folder** on the Accounts page; the most specific value wins.                                                                                                                                                                                                                        |
| Stored in    | **KConfig**: `plasma-impresariorc`, at the key. **KConfig, migrated from** a key: the same, copied once from that key of the profile's older QSettings file; see [Migration from the profile](#migration-from-the-profile). **Profile**: still in the profile's QSettings file, under the key shown.                                                             |
| Default      | The value used when nothing is stored. `""` is empty: an empty font or colour scheme follows Plasma.                                                                                                                                                                                                                                                             |
| Applies      | **On Save**: kept when the settings dialog is saved with Save or Apply, and dropped by Cancel unless Apply already saved it. **Immediately**: saved by its own dialog or control, and kept by Cancel. **On Save, with preview**: the window can show it before Save; Cancel goes back to what is saved. See [Applying and cancelling](#applying-and-cancelling). |
| Takes effect | **At once**: the window uses it after it is applied. **Restart**: at the next start. **Reconnect**: when each account connects again. The dialog notes the last two under the option.                                                                                                                                                                            |

## Applying and cancelling

The application settings dialog has three buttons, each of which explains
itself in its tooltip:

- **Save** saves the changes on every page and closes the dialog.
- **Apply** saves the changes on every page and keeps the dialog open. The
  window uses them at once, as after Save. Apply is always enabled: the dialog
  does not track which pages changed.
- **Cancel** closes the dialog without saving what changed since the last Save
  or Apply. What Apply saved stays.

Save and Apply first check every page; a page which is not valid is shown and
nothing is saved, so the dialog stays open. While a page is still saving, such
as a password being stored, the buttons are disabled.

Cancel also undoes what the dialog showed in the window before it was saved:

- A live preview on the Themes page goes back to the saved appearance, which
  includes what Apply saved, and the window's workspace appearance is applied
  on top again. Closing the dialog in any other way without saving does the
  same.
- The spell checker, address book and password plugins, which are switched
  while they are chosen, go back to those in use when the dialog opened or at
  the last Apply.

Some controls take effect at once rather than on Save. A short note under each
says that Cancel does not undo it, and screen readers read the note with the
control:

| Control                               | Group                   | What stays after Cancel                                                              |
| ------------------------------------- | ----------------------- | ------------------------------------------------------------------------------------ |
| Configure Notifications…              | Accounts, Notifications | The choices of that dialog, which it saves when it closes with OK                    |
| Plasma Notification Settings…         | Notifications           | What is changed in Plasma's settings; the note is shown only when they can be opened |
| Clear Search History                  | Search                  | The history is cleared                                                               |
| Manage Index…                         | Search                  | Pausing, leaving folders out and deleting the index                                  |
| Connect… and Disconnect (Nextcloud)   | Integrations            | The connected accounts                                                               |
| Import… and Undo Import (Plasma Opus) | Keyboard                | The imported keymap, together with the other changes on the Keyboard page            |

Everything else, including Reset Search Settings, Restore Default Keys, the
keymap file to follow, theme profiles, folder colour rules, theme imports and
the workspace buttons, waits for Save or Apply. Exports only write a file.

Account Settings has Save and Cancel but no Apply: saving reconnects the
account, whose connection its open tabs use, so the dialog closes to save.

### Saving problems and outside changes

Save and Apply also check that the application's settings files can be
written. When one cannot, the dialog stays open and a notice above the buttons
names the file and the reason: the file is read-only, its folder is read-only,
a folder has the file's name, a file stands where the folder should be, or the
file is not readable as settings. A full disk gives a general message. The
values stay pending in the dialog, not on disk; Cancel drops them, and Reload
reads the saved values again.

A required field can also be marked. Account Settings marks an empty IMAP or
SMTP host with a warning icon at the end of the field, and its tooltip says
the hostname is missing. The mark clears when the field changes. Save and Apply
show the first page with a marked field.

If another Plasma Impresario window or a text editor changes the application's
KConfig file (`plasma-impresariorc`) while the dialog is open, the dialog shows
a notice with **Reload** and **Keep My Changes**. Reload discards the edits made
in the dialog and shows the saved values. Keep My Changes keeps the edits, and
the next Save replaces the values changed outside. A value which the dialog
saved itself is not reported as a change from outside. The dialog watches the
folder of the file, because the file is replaced when it is saved.

### Resets and shared data

Every reset on these pages stays pending until Save or Apply, as other edits
do, and Cancel drops it. A reset that could discard work or reach past the
application asks first. The dialog refuses the action when no confirmation is
available, so it never runs unconfirmed.

| Reset                       | Where      | Asks first                                 | Removes                                        | Keeps                                                                                                            |
| --------------------------- | ---------- | ------------------------------------------ | ---------------------------------------------- | ---------------------------------------------------------------------------------------------------------------- |
| Reset Search Settings       | Search     | Yes                                        | The search defaults                            | Search history, the index and the other groups                                                                   |
| Restore Default Keys        | Keyboard   | Yes, and Cancel brings the saved keys back | The custom keys on the page, at Save           | The other groups                                                                                                 |
| Reset to Plasma Defaults    | Themes     | Yes                                        | Every global appearance option                 | Theme profiles, folder colour rules and account colours; Plasma's colours, fonts and icons are read, not changed |
| Reset one option            | Themes     | Only when its theme profile is shared      | That option in the layer it is set             | The other options; a shared profile's change reaches every workspace using it                                    |
| Clear (workspace overrides) | Workspaces | Yes, and names the workspace               | That workspace's appearance overrides, at Save | Other workspaces; Cancel keeps the overrides                                                                     |

Two kinds of data are kept apart. App-owned settings are the KConfig file, the
profile file, the account files and the state configuration; a reset changes
only these, and only at Save. Shared data is changed by none of the reset
pages: KDE Online Accounts, the password store (KWallet or the chosen password
plugin, which other applications also use), and Plasma's own colour scheme,
fonts and icons, which are read and never written. The note in the Passwords
section of the Privacy page says the same.

## Where settings are stored

| Store                                     | What it holds                                                                                                                                                                                                                             |
| ----------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `plasma-impresariorc` (KConfig)           | Every preference in the tables below unless marked **Profile**, account and folder overrides in `[Overrides]`, Theme options, theme profiles, folder colours, workspaces, keymap, Nextcloud accounts, migration markers in `[Migrations]` |
| Profile QSettings file                    | Plugin choices, the account list, identities, favorite tags, shortcuts, window geometry and pane sizes, and the copies of preferences kept for older versions                                                                             |
| `<profile>-<account id>.conf` (QSettings) | Each account's connection, identities, offline cache and search index                                                                                                                                                                     |
| State configuration (`openStateConfig()`) | Session state, not preferences: open tabs, last settings group, column sizes, what new mail was already announced                                                                                                                         |
| KWallet or the chosen password plugin     | Passwords; never in the files above, unless the cleartext plugin is chosen                                                                                                                                                                |

## Migration from the profile

Preferences which older versions kept in the profile's QSettings file are
copied to `plasma-impresariorc` once, when the main window starts, before
anything reads them. Every schema setting with a **migrated from** key takes
part.

| Rule             | Behaviour                                                                                                                        |
| ---------------- | -------------------------------------------------------------------------------------------------------------------------------- |
| Marker           | Entry `ProfilePreferences` of `[Migrations]`, version `1`. Once it is recorded the migration does not run again.                 |
| Values copied    | Only values the profile actually holds. A setting never changed is left out of KConfig and keeps following its default.          |
| Existing values  | A value already in KConfig wins and is not replaced.                                                                             |
| Invalid values   | A value which cannot be read as the setting's type, such as text for a number, is skipped and the default applies.               |
| The profile file | Left as it was, so an older version started afterwards still finds its settings. Nothing writes these keys to the profile again. |
| Resetting        | A setting reset to its default after the migration does not come back from the profile.                                          |
| Several profiles | `plasma-impresariorc` is shared by every profile, so the first profile started after the upgrade supplies the migrated values.   |

The rest of the profile file stays where it is for now:

| Kind                       | Keys                                                                                                                                                                | Why it stays                                                       |
| -------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------ |
| Replaced, read only        | `gui/msgList.showThreading`, `gui/msgList.hideRead`                                                                                                                 | Read as a fallback for profiles which predate their replacements   |
| Preferences tied to an API | `gui/onSystrayClose` (the answer to "don't ask again"), `favorite_tags`, `ShortcutHandler/Shortcuts`, `plugin/*`                                                    | Arrays, or read by the plugin and shortcut frameworks directly     |
| Window and session state   | `settings.version`, the `gui/sizeInMainWin*` groups (geometry, window state, splitters, list header, sidebar side, pane sizes), `gui/completeMessageWidgetGeometry` | State rather than preferences; a later move to `openStateConfig()` |
| Account data               | The account list, `identities`, `composer/noIdentity`; each account's own file                                                                                      | Account data, not preferences                                      |
| Credentials and trust      | `ssl.trustedPublicKeys`, the password plugin's storage                                                                                                              | Kept with the credentials                                          |

## General

| Setting                        | Key                          | Scope       | Stored in                                   | Default | Applies | Takes effect |
| ------------------------------ | ---------------------------- | ----------- | ------------------------------------------- | ------- | ------- | ------------ |
| Start minimized                | `General/StartMinimized`     | Application | KConfig, migrated from `gui/startMinimized` | `false` | On Save | Restart      |
| Show system tray icon          | `General/ShowTrayIcon`       | Application | KConfig, migrated from `gui/showSystray`    | `true`  | On Save | At once      |
| Keep running in the background | `Background/RunInBackground` | Application | KConfig                                     | `false` | On Save | At once      |
| Start after login              | `Background/StartAfterLogin` | Application | KConfig                                     | `false` | On Save | At once      |

Start after login needs running in the background, so the dialog turns it off
with it. Saving writes or removes the autostart entry at once; the entry is
used at the next Plasma login.

## Accounts

| Setting            | Key                 | Scope                | Stored in | Default | Applies | Takes effect |
| ------------------ | ------------------- | -------------------- | --------- | ------- | ------- | ------------ |
| Folder to start in | `Shell/StartFolder` | Application, account | KConfig   | `""`    | On Save | At once      |

The Accounts page also sets account and folder **overrides** of the settings
whose scope includes an account or a folder. They are kept in
`[Overrides][<account id>]` and its numbered `[Folder N]` subgroups, apply on
Save and take effect at once. The account list itself is in the profile file;
connection settings are in [their own table](#account-connection-settings).

Each override row has a check box which sets the value for the chosen account
or folder, and a note under it which says where the value comes from: **Set
for this account** or **Set for this folder** when the row is checked, and
otherwise **Inherited from account Work**, **Inherited from the application
settings** (a value saved on the Reading page) or **Inherited from the
application default** (nothing saved anywhere). A number's range and unit come
from the schema, such as 0 to 60 seconds for the mark-as-read delay.

Folders are listed only while their account is connected, together with any
folder that already has settings of its own; for an account that is not
connected the page says so. Which accounts and folders announce new mail is
not an override: the page's **Configure Notifications…** button opens the
dialog that chooses it, described under [Notifications](#notifications).

Pages whose settings can be overridden, so far only Reading, say how many
accounts and folders replace them, such as **Replaced for 2 accounts and 1
folder**, counting only saved overrides of accounts that still exist.
**Show Overrides…** there switches to the Accounts page.

## Appearance

| Setting                                            | Key                                    | Scope       | Stored in                                                   | Default        | Applies     | Takes effect |
| -------------------------------------------------- | -------------------------------------- | ----------- | ----------------------------------------------------------- | -------------- | ----------- | ------------ |
| Layout: row density                                | `Appearance/RowDensity`                | Application | KConfig                                                     | `"compact"`    | On Save     | At once      |
| Layout: focus                                      | `Appearance/FocusLayout`               | Application | KConfig                                                     | `false`        | On Save     | At once      |
| Folder sidebar                                     | `Appearance/MailboxSidebarPosition`    | Application | KConfig                                                     | `"left"`       | On Save     | At once      |
| Navigation toolbar edge                            | `Appearance/NavigationToolbarPosition` | Application | KConfig                                                     | `"left"`       | On Save     | At once      |
| Show the header above the window's columns         | `Appearance/ShowHeader`                | Application | KConfig                                                     | `false`        | On Save     | At once      |
| Use a monochrome icon in the system tray           | `Appearance/SymbolicTrayIcon`          | Application | KConfig                                                     | `false`        | On Save     | At once      |
| Open folders and messages in tabs                  | `Tabs/Enabled`                         | Application | KConfig                                                     | `false`        | On Save     | At once      |
| Tab bar in                                         | `Tabs/Region`                          | Application | KConfig                                                     | `"header"`     | On Save     | At once      |
| Tab bar orientation                                | `Tabs/Orientation`                     | Application | KConfig                                                     | `"horizontal"` | On Save     | At once      |
| Arrangement of the list and the reader (View menu) | `Appearance/Layout`                    | Application | KConfig, migrated from `gui/mainWindow.layout`              | `"compact"`    | Immediately | At once      |
| Show only subscribed folders (View menu)           | `MailboxList/ShowOnlySubscribed`       | Application | KConfig, migrated from `gui/mailboxList.showOnlySubscribed` | `false`        | Immediately | At once      |

The navigation toolbar edge takes `top`, `bottom`, `left`, `right`, `full-left`
or `full-right`. The full-height values run the toolbar the height of the window
on the left or right edge. The column values, `left-column-top`,
`left-column-bottom`, `right-column-top` and `right-column-bottom`, place the
toolbar across the top or bottom of the side column, so it shows and hides with
that column. While the one-at-a-time layout is on, a column value falls back to
its window edge until the layout is left.

The Layout preset is stored as the two Layout entries: Compact is `compact`
rows, Comfortable is `comfortable` rows, and Focus is comfortable rows with
`FocusLayout` on. Row density and the sidebar side can also be changed from
the window's menus, which save at once. The arrangement is `compact` (list
above the reader), `wide` (side by side) or `one-at-time`, and with the
subscribed-folders filter is set only from the View menu. Favorite tags, on the
same page, are kept in the profile file and saved with the dialog.

## Themes

| Setting                            | Key                                  | Scope       | Stored in | Default                                                              | Applies               | Takes effect |
| ---------------------------------- | ------------------------------------ | ----------- | --------- | -------------------------------------------------------------------- | --------------------- | ------------ |
| Colour scheme                      | `Theme/ColorScheme`                  | Application | KConfig   | `""`                                                                 | On Save, with preview | At once      |
| Accent colour                      | `Theme/AccentColor`                  | Application | KConfig   | `""`                                                                 | On Save, with preview | At once      |
| Custom colours                     | `Theme/CustomColors`                 | Application | KConfig   | `[]`                                                                 | On Save, with preview | At once      |
| Pane tint                          | `Theme/PaneTint`                     | Application | KConfig   | `"None"`                                                             | On Save, with preview | At once      |
| Pane tint colour                   | `Theme/PaneTintColor`                | Application | KConfig   | `#3daee9`                                                            | On Save, with preview | At once      |
| Pane tint strength (1 to 50)       | `Theme/PaneTintStrength`             | Application | KConfig   | `10`                                                                 | On Save, with preview | At once      |
| Background blur                    | `Theme/BackgroundBlur`               | Application | KConfig   | `false`                                                              | On Save, with preview | At once      |
| Window opacity (20 to 100 %)       | `Theme/WindowOpacity`                | Application | KConfig   | `100`                                                                | On Save, with preview | At once      |
| Pane opacity (20 to 100 %)         | `Theme/PaneOpacity`                  | Application | KConfig   | `100`                                                                | On Save, with preview | At once      |
| Panel opacity (20 to 100 %)        | `Theme/PanelOpacity`                 | Application | KConfig   | `100`                                                                | On Save, with preview | At once      |
| Corner radius                      | `Theme/CornerRadius`                 | Application | KConfig   | `"FollowStyle"`                                                      | On Save, with preview | At once      |
| Custom corner radius (0 to 24 px)  | `Theme/CustomCornerRadius`           | Application | KConfig   | `6`                                                                  | On Save, with preview | At once      |
| Divider visibility                 | `Theme/Dividers`                     | Application | KConfig   | `"FollowStyle"`                                                      | On Save, with preview | At once      |
| Reveal dividers on hover           | `Theme/RevealDividersOnHover`        | Application | KConfig   | `true`                                                               | On Save, with preview | At once      |
| Tree lines                         | `Theme/TreeLines`                    | Application | KConfig   | `"FollowStyle"`                                                      | On Save, with preview | At once      |
| Tree line colouring                | `Theme/TreeLineColors`               | Application | KConfig   | `"Neutral"`                                                          | On Save, with preview | At once      |
| Tree line colour                   | `Theme/TreeLineColor`                | Application | KConfig   | `#3daee9`                                                            | On Save, with preview | At once      |
| Tree line colours by level         | `Theme/TreeLinePalette`              | Application | KConfig   | `["#3daee9", "#27ae60", "#f67400", "#da4453", "#9b59b6", "#fdbc4b"]` | On Save, with preview | At once      |
| Message rows or cards              | `Theme/MessageListStyle`             | Application | KConfig   | `"Rows"`                                                             | On Save, with preview | At once      |
| Striped message list               | `Theme/StripeRows`                   | Application | KConfig   | `true`                                                               | On Save, with preview | At once      |
| Striped folder tree                | `Theme/StripeFolderTree`             | Application | KConfig   | `false`                                                              | On Save, with preview | At once      |
| Hover highlight                    | `Theme/HoverHighlight`               | Application | KConfig   | `true`                                                               | On Save, with preview | At once      |
| Selection style                    | `Theme/SelectionStyle`               | Application | KConfig   | `"FollowStyle"`                                                      | On Save, with preview | At once      |
| Folder colour style                | `Theme/FolderColorStyle`             | Application | KConfig   | `"Icon"`                                                             | On Save, with preview | At once      |
| Folder colour rules                | `Theme/FolderColorRules`             | Application | KConfig   | `[]`                                                                 | On Save, with preview | At once      |
| Message list font                  | `Theme/MessageListFont`              | Application | KConfig   | `""`                                                                 | On Save, with preview | At once      |
| Folder tree font                   | `Theme/FolderTreeFont`               | Application | KConfig   | `""`                                                                 | On Save, with preview | At once      |
| Message header font                | `Theme/MessageHeaderFont`            | Application | KConfig   | `""`                                                                 | On Save, with preview | At once      |
| Plain-text message font            | `Theme/PlainTextFont`                | Application | KConfig   | `""`                                                                 | On Save, with preview | At once      |
| Tab font                           | `Theme/TabFont`                      | Application | KConfig   | `""`                                                                 | On Save, with preview | At once      |
| Status bar font                    | `Theme/StatusBarFont`                | Application | KConfig   | `""`                                                                 | On Save, with preview | At once      |
| Spacing (50 to 200 %)              | `Theme/SpacingScale`                 | Application | KConfig   | `100`                                                                | On Save, with preview | At once      |
| Tab shape                          | `Theme/TabShape`                     | Application | KConfig   | `"FollowStyle"`                                                      | On Save, with preview | At once      |
| Active tab indicator               | `Theme/TabIndicator`                 | Application | KConfig   | `"Line"`                                                             | On Save, with preview | At once      |
| Colour strength on tabs            | `Theme/TabColorStrength`             | Application | KConfig   | `"Text"`                                                             | On Save, with preview | At once      |
| Status bar style                   | `Theme/StatusBarStyle`               | Application | KConfig   | `"FollowStyle"`                                                      | On Save, with preview | At once      |
| Animation speed                    | `Theme/Animations`                   | Application | KConfig   | `"FollowPlasma"`                                                     | On Save, with preview | At once      |
| Custom stylesheet in use           | `Theme/UseCustomStyleSheet`          | Application | KConfig   | `false`                                                              | On Save, with preview | At once      |
| Custom stylesheet                  | `Theme/CustomStyleSheet`             | Application | KConfig   | `""`                                                                 | On Save, with preview | At once      |
| Suspend effects with high contrast | `Theme/SuspendEffectsInHighContrast` | Application | KConfig   | `true`                                                               | On Save, with preview | At once      |

Options left at their defaults are not stored, so that they keep following
Plasma. A theme profile, an activity's workspace overrides and high contrast
can each replace these values; see the
[layering in M13.08](../refinements/07-settings-and-notifications.md).

Each option not at Plasma's value shows its source under its editor, in the
order Plasma Opus shares: **Plasma defaults**, **Global theme profile** (these
settings, which applying or following a profile writes into), **Workspace
override** (the active workspace's own value, or the option it takes from its
theme profile) and **Custom stylesheet** (with the layer that holds it).
**Reset** removes that one layer's value, and the source then shows the layer
below:

- A global value returns to Plasma's.
- A workspace's own value is removed from the workspace.
- An option a workspace selects from its profile is deselected for that
  workspace; the profile is unchanged.
- A value of a profile the workspace uses whole returns to Plasma's in that
  profile, after a confirmation, as other workspaces may use it.

Workspace changes are saved with the Workspaces group. With a high-contrast
colour scheme and **Suspend effects with high contrast** on, blur,
translucency, tints, corner radii, tab colours and the stylesheet say they are
suspended. Theme
profiles (`[ThemeProfiles]`), account colours (`[AccountColors]`), folder
colours (`[FolderColors]`) and the followed theme file are saved with the
dialog and take effect at once.

## Reading

| Setting                                   | Key                        | Scope                        | Stored in                                             | Default | Applies     | Takes effect |
| ----------------------------------------- | -------------------------- | ---------------------------- | ----------------------------------------------------- | ------- | ----------- | ------------ |
| Automatically mark messages as read       | `Reading/AutoMarkRead`     | Application, account, folder | KConfig, migrated from `autoMarkRead/enabled`         | `true`  | On Save     | At once      |
| Seconds before marking as read            | `Reading/MarkReadDelay`    | Application, account, folder | KConfig, migrated from `autoMarkRead/seconds`         | `0`     | On Save     | At once      |
| Show plain text instead of HTML           | `Reading/PreferPlainText`  | Application, account, folder | KConfig, migrated from `gui/preferPlaintextRendering` | `true`  | On Save     | At once      |
| Message colours (reader's context menu)   | `Reading/ContentColors`    | Application                  | KConfig, migrated from `gui/msgView.colorScheme`      | `0`     | Immediately | At once      |
| Default drop action in the folder sidebar | `Reading/FolderDropAction` | Application                  | KConfig, migrated from `gui/mboxList.dropAction`      | `"ask"` | On Save     | At once      |

The drop action is `ask`, `move` or `copy`. The plain-text choice applies to the
next message opened. Message colours are `0` (Plasma's colours, which the
message may override), `1` (Plasma's colours adjusted for contrast) or `2`
(black on white); another number falls back to `0`.

## Composition

Composition has no schema settings of its own. Its two choices are plugin
names kept in the profile file and switched as soon as they are picked; Cancel
switches back to the plugin in use before.

| Setting        | Stored in                     | Default            | Applies                       | Takes effect |
| -------------- | ----------------------------- | ------------------ | ----------------------------- | ------------ |
| Spell checking | Profile `plugin/spellchecker` | none               | Immediately, undone by Cancel | At once      |
| Address book   | Profile `plugin/addressbook`  | `abookaddressbook` | Immediately, undone by Cancel | At once      |

Identities and signatures belong to each account; see
[account connection settings](#account-connection-settings).

## Privacy

| Setting                                                     | Key                          | Scope       | Stored in                                                | Default    | Applies | Takes effect |
| ----------------------------------------------------------- | ---------------------------- | ----------- | -------------------------------------------------------- | ---------- | ------- | ------------ |
| Reveal Plasma Impresario's version and platform information | `Privacy/RevealVersions`     | Application | KConfig, migrated from `interoperability/revealVersions` | `true`     | On Save | Reconnect    |
| Show mail in Plasma search                                  | `PlasmaSearch/ShowMail`      | Application | KConfig                                                  | `false`    | On Save | At once      |
| What Plasma widgets may show                                | `PlasmaWidgets/Share`        | Application | KConfig                                                  | `"counts"` | On Save | At once      |
| Scan attachments before opening them                        | `MailSafety/ScanAttachments` | Application | KConfig                                                  | `false`    | On Save | At once      |
| Move mail marked as junk                                    | `MailSafety/MoveJunk`        | Application | KConfig                                                  | `false`    | On Save | At once      |
| clamd socket (not in the dialog)                            | `MailSafety/ClamdSocket`     | Application | KConfig                                                  | `""`       | On Save | At once      |

Revealing versions affects the IMAP `ID` command, sent when an account
connects, and the `User-Agent` of mail written after Save. Plasma widgets may
show `nothing`, `counts`, `senders` or `subjects`; an unknown stored value
shows nothing. An empty clamd socket is found automatically.

| Setting           | Stored in                 | Default                                                                                | Applies                       | Takes effect |
| ----------------- | ------------------------- | -------------------------------------------------------------------------------------- | ----------------------------- | ------------ |
| Keep passwords in | Profile `plugin/password` | `qtkeychainpassword`, or `cleartextpassword` for profiles with old cleartext passwords | Immediately, undone by Cancel | At once      |

## Notifications

| Setting                                   | Key                                        | Scope       | Stored in | Default | Applies     | Takes effect |
| ----------------------------------------- | ------------------------------------------ | ----------- | --------- | ------- | ----------- | ------------ |
| Show the unread count on the task manager | `DesktopFeedback/UnreadCountOnTaskManager` | Application | KConfig   | `true`  | On Save     | At once      |
| Quiet while the window is active          | `Notifications/QuietWhileActive`           | Application | KConfig   | `true`  | Immediately | At once      |
| Show sender and subject                   | `Notifications/ShowContent`                | Application | KConfig   | `true`  | Immediately | At once      |
| Minutes between summaries (1 to 1440)     | `Notifications/SummaryMinutes`             | Application | KConfig   | `15`    | Immediately | At once      |

The last three, and each account's announcement settings, are set in
Configure Notifications, which saves when it is confirmed; its summary interval
offers the whole stored range, and a stored value outside it is read as the
nearest limit. Per account they are in `[Notifications][Account <account id>]`:

| Setting                   | Entry              | Default               |
| ------------------------- | ------------------ | --------------------- |
| How new mail is announced | `Mode`             | each message (`each`) |
| Show sender and subject   | `ShowContent`      | not set: inherited    |
| Folders announced as well | `AnnouncedFolders` | none                  |
| Folders kept quiet        | `QuietFolders`     | none                  |

An account's `ShowContent`, `true` or `false`, replaces
`Notifications/ShowContent` for that account; without it the account follows
`Notifications/ShowContent`, and choosing **As for every account** again
removes it. When it is hidden, the notification gives only how many messages
came to which folder. Removing the account removes its subgroup. POP3 and JMAP
accounts are listed in Configure Notifications with their choices disabled,
as their new mail is not announced; what is stored for them is kept.

Popups, sounds and Do Not Disturb are left to Plasma's own notification
settings, which this application neither reads nor writes. **Plasma
Notification Settings…** on the Notifications page opens them on this
application's events (`plasma-impresario.notifyrc`) with
`kcmshell6 kcm_notifications --args "--notifyrc plasma-impresario"`. Without
`kcmshell6` the button is disabled and the page says to use System Settings
instead.

## Search

| Setting                               | Key                              | Scope       | Stored in                                   | Default       | Applies     | Takes effect |
| ------------------------------------- | -------------------------------- | ----------- | ------------------------------------------- | ------------- | ----------- | ------------ |
| Search in                             | `Search/DefaultPlaces`           | Application | KConfig                                     | `"current"`   | On Save     | At once      |
| Search with the index                 | `Search/UseIndex`                | Application | KConfig                                     | `"automatic"` | On Save     | At once      |
| Searches kept                         | `Search/HistoryLimit`            | Application | KConfig                                     | `20`          | On Save     | At once      |
| Remember searches                     | `QuickSearch/RememberSearches`   | Application | KConfig                                     | `true`        | On Save     | At once      |
| Suggest while typing                  | `QuickSearch/SuggestWhileTyping` | Application | KConfig                                     | `true`        | On Save     | At once      |
| Raw IMAP search (search field's menu) | `QuickSearch/AllowRawSearch`     | Application | KConfig, migrated from `gui/allowRawSearch` | `false`       | Immediately | At once      |

Reset Search Settings removes the `[Search]` and `[QuickSearch]` groups on
Save, so that the defaults apply again, and keeps the history and the indexes.
Remembering and suggesting can also be switched from the search field's menu,
which saves at once. Each account's offline index is listed here but stored
with the account; see the next table.

## Integrations

| Setting                                           | Key                           | Scope       | Stored in | Default | Applies | Takes effect |
| ------------------------------------------------- | ----------------------------- | ----------- | --------- | ------- | ------- | ------------ |
| Offer to turn messages into calendar events       | `Integrations/MailToCalendar` | Application | KConfig   | `true`  | On Save | At once      |
| Offer to save messages as notes                   | `Integrations/MailToNotes`    | Application | KConfig   | `true`  | On Save | At once      |
| Notes folder                                      | `Integrations/NotesFolder`    | Application | KConfig   | `""`    | On Save | At once      |
| Save notes to the folder of the current workspace | `Integrations/WorkContext`    | Application | KConfig   | `true`  | On Save | At once      |

A setting whose integration is missing keeps its value and is shown disabled
with the reason, including saving notes to the folder of the current
workspace, which needs the notes integration. Nextcloud accounts are kept in
`[Nextcloud]` without their app passwords, which are in the password store;
accounts from KDE Online Accounts are found again at each start.

## Workspaces

| Setting                                                      | Key                         | Scope       | Stored in | Default | Applies | Takes effect |
| ------------------------------------------------------------ | --------------------------- | ----------- | --------- | ------- | ------- | ------------ |
| Show a workspace's account when its activity becomes current | `Workspaces/FollowActivity` | Application | KConfig   | `true`  | On Save | At once      |

The workspaces themselves (name, Plasma Activity, notes folder, appearance and
theme profile) are a list in `[Workspaces]`, saved with the dialog.
Without the Activity Manager, following activities and a workspace's choice of
activity are disabled, and both say why, beside the option and in the
activity list's tooltip and accessible description.

## Keyboard

| Setting                                | Key                           | Scope       | Stored in | Default | Applies | Takes effect |
| -------------------------------------- | ----------------------------- | ----------- | --------- | ------- | ------- | ------------ |
| Use Vim-style keys                     | `Keyboard/VimMode`            | Application | KConfig   | `false` | On Save | At once      |
| Wait for the next key (ms)             | `Keyboard/VimTimeout`         | Application | KConfig   | `1000`  | On Save | At once      |
| Show which keys can follow             | `Keyboard/VimHints`           | Application | KConfig   | `true`  | On Save | At once      |
| Show hints after (ms)                  | `Keyboard/VimHintDelay`       | Application | KConfig   | `500`   | On Save | At once      |
| Follow changes to a shared keymap file | `Keyboard/FollowSharedKeymap` | Application | KConfig   | `false` | On Save | At once      |

Bindings are in `[Keymap]`, with the ones replaced by the last import in
`[KeymapBackup]`; the followed keymap file is stored with them. Import and
following also read Plasma Opus keymap files, and **Export for Plasma Opus…**
writes one; see [Keymap files](../integrations/plasma-opus.md#keymap-files).

## Account connection settings

These are account data rather than preferences, so they are not in the schema.
They are edited in Account Settings, whose note above the tabs names the
account and points to **Application › Settings…** for the settings of the
whole application, and kept in the account's own file,
`<profile>-<account id>.conf`. Saving Account Settings closes and reopens the
connection of the account shown, so **Reconnects on Save** needs no further
step.

| Page         | Holds                                                                                              | Takes effect                                                     |
| ------------ | -------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------- |
| Identities   | Sender identities and signatures                                                                   | At once                                                          |
| IMAP         | Server, port, encryption, user, authentication, proxy, network check, IDLE renewal, archive folder | Reconnects on Save                                               |
| POP3         | Server, port, encryption, how long mail is kept on the server, check interval                      | Reconnects on Save                                               |
| JMAP         | Session URL, authentication, check interval, sending through JMAP                                  | Reconnects on Save                                               |
| Offline      | What is kept offline and for how many days, watched folders                                        | Reconnects on Save                                               |
| Search index | Index on or off, decrypted mail, attachments and their size limit                                  | Reconnects on Save; from the Search page, at the next connection |
| SMTP         | Server, port, encryption, authentication, how mail is sent                                         | Next message sent                                                |

The account's index switches are also shown on the Search page, which says
that they take effect when the account connects again.
