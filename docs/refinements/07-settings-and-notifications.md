# Settings and notifications refinement

**[Documentation](../README.md)** ·
**[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Refinements](README.md)** ·
**[Previous: Security and privacy](06-security-and-privacy.md)** ·
**[Next: Desktop, services, and assets](08-desktop-services-and-assets.md)**

This page is the source of truth for the M13.08 plan: its goal, acceptance
criteria and current baseline. The [roadmap](../ROADMAP.md#m13-refinements)
owns the item list and the
[project board](https://github.com/users/mikepadiernos/projects/4) owns status;
statuses are as of 2026-12-01.

Legend: ![Backlog][backlog] on the project board, not started ·
![Defined][defined] scoped, not started ·
![Development][development] in progress ·
![Merged][merged] merged into `main`

| Roadmap subsection                                                  | Parent issue                                                        | Board                       | Items       |
| ------------------------------------------------------------------- | ------------------------------------------------------------------- | --------------------------- | ----------- |
| [M13.08: Settings and notifications](../ROADMAP.md#m13-refinements) | [#27](https://github.com/mikepadiernos/plasma-impresario/issues/27) | ![Development][development] | 13, 11 done |

## Goal

Refine settings organization, defaults, workspace preferences, notifications,
status output and background-task feedback so that settings are easy to find
and predictable, notifications stay useful without noise, and background
failures are visible.

## Acceptance criteria

- Settings are discoverable and legible without requiring deep product
  knowledge.
- Notification behavior remains useful without becoming noisy or invasive.
- Background failures are visible, actionable, and understandable.
- Defaults and overrides remain predictable across app restarts and account
  changes.

## Current baseline

M13.08 work started on 2026-11-29 with the settings contract items
[#553](https://github.com/mikepadiernos/plasma-impresario/issues/553)–[#556](https://github.com/mikepadiernos/plasma-impresario/issues/556).
Settings and workspace configuration were built in
[M08](../ROADMAP.md#m08-settings-and-workspace-configuration)
([#9](https://github.com/mikepadiernos/plasma-impresario/issues/9),
![Merged][merged]). The features this subsection refines:

- **Settings:** **Application › Settings…** (`SettingsDialog`, with appearance
  in `ThemeGroup`) and **Application › Account Settings…**, also on each
  account's header menu. Account Settings names its account above the tabs and
  points to the application's settings. On the Accounts page each override
  says whether its value is set there or inherited from the account, the
  application settings or the application default, and the Reading page says
  how many accounts and folders replace its settings, with **Show
  Overrides…** ([#189](https://github.com/mikepadiernos/plasma-impresario/issues/189)).
- **Applying and cancelling:** the application settings have **Save**,
  **Apply** and **Cancel**, each explained in its tooltip; Apply saves without
  closing and Cancel then keeps what was applied. Cancel takes a live Themes
  preview back to the saved appearance. Controls that take effect at once,
  such as Configure Notifications…, Clear Search History, Manage Index…,
  Nextcloud Connect… and Disconnect and the keymap import, carry a note that
  Cancel does not undo them. Account Settings keeps Save and Cancel only,
  because saving reconnects the account
  ([#193](https://github.com/mikepadiernos/plasma-impresario/issues/193);
  [Applying and cancelling](../reference/settings.md#applying-and-cancelling)).
- **Saving problems and outside changes:** when a settings file cannot be
  written, the dialog stays open with a notice that names the file and the
  reason; an empty IMAP or SMTP host is marked on its field; and a change to
  the file by another window or an editor, made while the dialog is open,
  offers **Reload** or **Keep My Changes**
  ([Saving problems and outside changes](../reference/settings.md#saving-problems-and-outside-changes)).
- **Resets:** Reset Search Settings, Restore Default Keys, Reset to Plasma
  Defaults, the reset of a single theme option and Clear workspace overrides
  ask before they change anything, and stay pending until Save. Restore
  Default Keys and Clear keep the saved values on Cancel. The passwords section
  on the Privacy page says that no reset changes saved passwords, which are
  shared with other applications. The reset table in the
  [settings reference](../reference/settings.md#resets-and-shared-data) lists
  what each reset removes and keeps
  ([#195](https://github.com/mikepadiernos/plasma-impresario/issues/195)).
- **Notifications:** **Application › Configure Notifications…** chooses which
  accounts and folders announce new mail, how often summaries come, whether
  to wait while the window is in use and whether senders and subjects are
  shown, for every account and, where it should differ, per account. Folders
  are checked in the account's folder list; an account that has not connected
  lists the folders saved so far and takes others by name. A preview line
  shows what a notification of the selected folder would reveal, as the
  choices change. POP3 and JMAP accounts are listed with their choices
  disabled and a note saying their new mail is not announced
  ([#191](https://github.com/mikepadiernos/plasma-impresario/issues/191)).
  Popups, sounds and Do Not Disturb for the `accountNeedsAttention`,
  `newMail` and `automationProblem` events are Plasma's; **Plasma Notification
  Settings…** on the Notifications settings page opens them through
  `kcmshell6`. Each folder has **Mailbox › Notify About New Mail**, whose
  tooltip and status tip say why it is disabled when it is. When a
  background account needs attention, the notification offers **Open
  Account** and, where relevant, **Sign In**.
- **Background activity:** **Application › Activity…** (`ActivityDialog`)
  lists background work and its results, with an Account column and a filter
  for one account or the application's own work. A read-only details pane
  shows everything known about the selected entry, including the underlying
  error or the server's reply, and **Copy Details** or Ctrl+C copies it as
  plain text. A note says the history lasts for this session only. Protocol
  errors, failed virus scans with clamd's reason, every refused rule action
  with **Open Settings**, and offline text downloads with **Retry** are kept
  there rather than only in a message box or a status. **Check Mail** with no
  account online leaves a warning in the window's notification bar that offers
  **Go Online** and **Show Activity…**, rather than a passing status message.

Nothing has been checked in a real Plasma session; that is
[M14: Real Plasma session verification](../ROADMAP.md#m14-real-plasma-session-verification)
([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319),
![Defined][defined]).

## Refinements

[#553](https://github.com/mikepadiernos/plasma-impresario/issues/553)–[#556](https://github.com/mikepadiernos/plasma-impresario/issues/556), [#188](https://github.com/mikepadiernos/plasma-impresario/issues/188)–[#194](https://github.com/mikepadiernos/plasma-impresario/issues/194) are Completed and closed, [#195](https://github.com/mikepadiernos/plasma-impresario/issues/195) is in Review and [#196](https://github.com/mikepadiernos/plasma-impresario/issues/196) is Defined.

| Refinement                                                                                                                            | Issue                                                                 |
| ------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------- |
| Refine settings organization, defaults, workspace preferences, notifications, status output, and background-task feedback             | [#188](https://github.com/mikepadiernos/plasma-impresario/issues/188) |
| Make global, account, and folder settings distinguishable and explain inherited defaults                                              | [#189](https://github.com/mikepadiernos/plasma-impresario/issues/189) |
| Keep settings searchable and validate persistence, reset behavior, and unavailable integration states                                 | [#190](https://github.com/mikepadiernos/plasma-impresario/issues/190) |
| Offer per-account and per-folder notification controls with privacy-conscious message previews                                        | [#191](https://github.com/mikepadiernos/plasma-impresario/issues/191) |
| Surface sync, rule, and background-task failures with actionable details rather than silent status changes                            | [#192](https://github.com/mikepadiernos/plasma-impresario/issues/192) |
| Explain Apply, OK, and Cancel behavior, including live previews and changes committed immediately by external dialogs                 | [#193](https://github.com/mikepadiernos/plasma-impresario/issues/193) |
| Validate settings inline, explain unavailable options, and report save failures or conflicting external changes                       | [#194](https://github.com/mikepadiernos/plasma-impresario/issues/194) |
| Confirm page-specific or global resets and distinguish app-owned settings from shared KDE data and credentials                        | [#195](https://github.com/mikepadiernos/plasma-impresario/issues/195) |
| Keep settings search, keyboard navigation, and unsaved edits responsive while loading larger account or provider lists                | [#196](https://github.com/mikepadiernos/plasma-impresario/issues/196) |
| Record every setting's default, key and scope, apply mode and restart or reconnect requirement in the schema and a settings reference | [#553](https://github.com/mikepadiernos/plasma-impresario/issues/553) |
| Move durable preferences from the profile `QSettings` to KConfig with an additive, tested migration                                   | [#554](https://github.com/mikepadiernos/plasma-impresario/issues/554) |
| Document settings that have Plasma Opus equivalents and record intentional differences                                                | [#555](https://github.com/mikepadiernos/plasma-impresario/issues/555) |
| Show which appearance layer supplies each theme value and reset a value to the layer below                                            | [#556](https://github.com/mikepadiernos/plasma-impresario/issues/556) |

## Shared settings requirements

The shared contract for Plasma Opus and Plasma Impresario sets the rules below
for settings. This check, made on 2026-11-29 against `main`, records how far
each rule is met and which issue covers the gap.

Legend: ![Met][met] implemented and tested ·
![Partial][partial] implemented in part ·
![Gap][gap] not implemented

| Rule                                                                                     | State               | Current behavior                                                                                                                                                                                                                                                                                                                                                            | Covered by                                                                                                                                                                                              |
| ---------------------------------------------------------------------------------------- | ------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Group settings by user task with little nesting                                          | ![Met][met]         | Twelve groups in `SettingsSchema::Group`, one level deep with tabs or sections; compared with Plasma Opus's dialog and its M32.04 plan in [Grouping and labels](../integrations/plasma-opus.md#grouping-and-labels), and **Theme** renamed **Themes** to match                                                                                                              | [#188](https://github.com/mikepadiernos/plasma-impresario/issues/188), [#555](https://github.com/mikepadiernos/plasma-impresario/issues/555)                                                            |
| Keep durable preferences in KConfig and session state in `openStateConfig()`             | ![Partial][partial] | Every schema preference is in KConfig, moved once from the profile ([migration](../reference/settings.md#migration-from-the-profile)); tabs, selections, search history and folder positions use `openStateConfig()`, but window geometry and pane sizes, favorite tags, shortcuts and plugin choices stay in the profile `QSettings`                                       | [#554](https://github.com/mikepadiernos/plasma-impresario/issues/554), [#496](https://github.com/mikepadiernos/plasma-impresario/issues/496)                                                            |
| Document each setting's default, key and scope, apply mode and restart or reconnect need | ![Met][met]         | The schema records key, scope, default, apply mode and restart or reconnect need; [the settings reference](../reference/settings.md) documents every setting and `test_SettingsReference` checks it against the code                                                                                                                                                        | [#553](https://github.com/mikepadiernos/plasma-impresario/issues/553), [#193](https://github.com/mikepadiernos/plasma-impresario/issues/193)                                                            |
| Keep equivalent settings aligned with Plasma Opus and document differences               | ![Met][met]         | Keys, defaults, scopes, apply modes and intentional differences in [Equivalent settings](../integrations/plasma-opus.md#equivalent-settings), with the theme tokens in [the shared design system](../integrations/plasma-opus-design-system.md); the hint delay now matches. Keymap files are not yet interchangeable ([#498](../CAVEATS.md#vim-mode-and-shared-shortcuts)) | [#555](https://github.com/mikepadiernos/plasma-impresario/issues/555)                                                                                                                                   |
| Migrate additively: read old, write new, keep the user's choice                          | ![Met][met]         | `SettingsStore::migrateProfile()` copies each legacy profile value once, keeps values already in KConfig, skips invalid ones, leaves the profile for older versions and records `[Migrations] ProfilePreferences=1`; account migrations exist as before                                                                                                                     | [#554](https://github.com/mikepadiernos/plasma-impresario/issues/554)                                                                                                                                   |
| Respect theme, fonts, scale, color scheme, reduced motion and high contrast              | ![Partial][partial] | Plasma values are the defaults, `AnimationDurationFactor` is read and high contrast suspends effects; unverified in a Plasma session                                                                                                                                                                                                                                        | [#153](https://github.com/mikepadiernos/plasma-impresario/issues/153), [#157](https://github.com/mikepadiernos/plasma-impresario/issues/157), [M14](../ROADMAP.md#m14-real-plasma-session-verification) |
| Layer appearance: Plasma, profile, workspace override, stylesheet                        | ![Met][met]         | The layers apply in this order (`test_Theme::layering`, `workspaceAppearance`); the Themes page names each value's source and resets one layer at a time, and says which options high contrast suspends (`test_Theme::layerSources`, `test_SettingsDialog`); see [Themes](../reference/settings.md#themes)                                                                  | [#556](https://github.com/mikepadiernos/plasma-impresario/issues/556)                                                                                                                                   |
| Validate imported profiles and stylesheets strictly                                      | ![Met][met]         | 512 KiB profile and 64 KiB stylesheet limits, no `@`-rules or `qproperty-`, `url()` only for Qt resources, balance checks, aliases and skipped unknown options (`test_Theme`)                                                                                                                                                                                               | [#186](https://github.com/mikepadiernos/plasma-impresario/issues/186)                                                                                                                                   |
| Test defaults, migrations, round trips, aliases and fallbacks                            | ![Met][met]         | `test_SettingsSchema`, `test_SettingsStore`, `test_SettingsReference` and `test_Theme` cover defaults, the preference migration, round trips, documented values, aliases and invalid profiles                                                                                                                                                                               | [#553](https://github.com/mikepadiernos/plasma-impresario/issues/553), [#554](https://github.com/mikepadiernos/plasma-impresario/issues/554)                                                            |

## Related caveats and issues

| Caveat                                                                                   | Issue                                                                 | Board               |
| ---------------------------------------------------------------------------------------- | --------------------------------------------------------------------- | ------------------- |
| [Settings and workspaces](../CAVEATS.md#settings-and-workspaces)                         | [#496](https://github.com/mikepadiernos/plasma-impresario/issues/496) | ![Backlog][backlog] |
| [New mail notifications and activity](../CAVEATS.md#new-mail-notifications-and-activity) | [#492](https://github.com/mikepadiernos/plasma-impresario/issues/492) | ![Backlog][backlog] |

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[defined]: https://img.shields.io/badge/Defined-57606a
[development]: https://img.shields.io/badge/Development-9a6700
[merged]: https://img.shields.io/badge/Merged-8250df
[met]: https://img.shields.io/badge/Met-1a7f37
[partial]: https://img.shields.io/badge/Partial-9a6700
[gap]: https://img.shields.io/badge/Gap-cf222e
