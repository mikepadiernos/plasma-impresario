# Plasma Opus integrations

**[Documentation](../README.md)** · **[Integrations](README.md)** ·
**[Roadmap](../ROADMAP.md)** ·
**[Shared design system](plasma-opus-design-system.md)** ·
**[KDE Plasma](kde-plasma.md)** · **[Microsoft](microsoft.md)**

This guide is the source of truth for the workflows Plasma Impresario shares
with the [Plasma Opus](https://github.com/mikepadiernos/plasma-opus) file
manager: files, search, workspaces, themes, keyboard profiles and the planned
calendar, contacts and notes handoffs. The appearance tokens and theme profile
format belong to the [shared design system](plasma-opus-design-system.md).
Statuses are as of 2026-11-29.

Legend: ![Needs verification][needs-verification] implemented, not yet tried
with Plasma Opus in a Plasma session · ![Planned][planned] not implemented

> [!NOTE]
>
> Plasma Impresario stays fully usable without a companion application. Every
> shared workflow uses a standard desktop interface (the XDG portal, KIO,
> `org.freedesktop.FileManager1`, Plasma Activities, exported profile files)
> or an explicit handoff, and works the same with another file manager.
> Neither app reads or writes the other's configuration.

## Contents

- [Status](#status)
- [Plasma Opus features to use](#plasma-opus-features-to-use)
- [Files and document handoff](#files-and-document-handoff)
- [Search and indexing](#search-and-indexing)
- [Workspaces and Plasma Activities](#workspaces-and-plasma-activities)
- [Themes and appearance](#themes-and-appearance)
- [Vim mode and shortcuts](#vim-mode-and-shortcuts)
- [Calendar and scheduling](#calendar-and-scheduling)
- [Contacts and address books](#contacts-and-address-books)
- [Notes and journal](#notes-and-journal)
- [Actions, reminders and status](#actions-reminders-and-status)

## Status

The implemented workflows were built in
[M05](../ROADMAP.md#m05-search-and-indexing),
[M06](../ROADMAP.md#m06-desktop-integration-and-provider-support),
[M08](../ROADMAP.md#m08-settings-and-workspace-configuration),
[M09](../ROADMAP.md#m09-themes-and-branding-foundation) and
[M12](../ROADMAP.md#m12-nextcloud-and-digital-asset-management), all merged,
and have offscreen tests only. Trying them with Plasma Opus in a real Plasma
session belongs to
[M14](../ROADMAP.md#m14-real-plasma-session-verification). The calendar,
contacts, notes and Opus-aware mail-flow work is planned in
[M13](../ROADMAP.md#m13-refinements), with every issue in the Backlog.

| Area                                                                  | Status                                    | Current behavior                                                                                                                                                          | Roadmap                                                                                                                                                                                                                    |
| --------------------------------------------------------------------- | ----------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [Files and document handoff](#files-and-document-handoff)             | ![Needs verification][needs-verification] | Portal file chooser with the KDE dialog as fallback, **Show in Folder** through `org.freedesktop.FileManager1`, files handed over with `mailto:` or `--attach`, KIO drops | M06.01, M06.03                                                                                                                                                                                                             |
| [Search and indexing](#search-and-indexing)                           | ![Needs verification][needs-verification] | **Find Saved Files…** opens Baloo or live search in the default file manager; `mid:` and `--message-id` open a message; query syntax follows Plasma Opus M21              | M05.02, M05.06                                                                                                                                                                                                             |
| [Workspaces and Plasma Activities](#workspaces-and-plasma-activities) | ![Needs verification][needs-verification] | **Workspaces** group accounts, a notes folder and a Plasma Activity; the window can follow the current Activity                                                           | M08                                                                                                                                                                                                                        |
| [Themes and appearance](#themes-and-appearance)                       | ![Needs verification][needs-verification] | Import, follow and export theme profiles in Plasma Opus's format                                                                                                          | M09                                                                                                                                                                                                                        |
| Spacing and theme in step with Plasma Opus                            | ![Planned][planned]                       | The shared spacing, accent, corner and divider options exist; keeping them in step is not implemented                                                                     | M13.02 [#487](https://github.com/mikepadiernos/plasma-impresario/issues/487)                                                                                                                                               |
| [Vim mode and shortcuts](#vim-mode-and-shortcuts)                     | ![Needs verification][needs-verification] | Optional Vim mode, off by default; keyboard profiles are exported, imported with a preview or followed                                                                    | M08                                                                                                                                                                                                                        |
| Nextcloud handoff                                                     | ![Needs verification][needs-verification] | Lists the Nextcloud accounts of KDE Online Accounts and reviews a share link handed over with `--nextcloud-share` before inserting it into a draft                        | M12                                                                                                                                                                                                                        |
| [Calendar and scheduling](#calendar-and-scheduling)                   | ![Planned][planned]                       | Not implemented                                                                                                                                                           | M13.10 [#204](https://github.com/mikepadiernos/plasma-impresario/issues/204)–[#208](https://github.com/mikepadiernos/plasma-impresario/issues/208)                                                                         |
| [Contacts and address books](#contacts-and-address-books)             | ![Planned][planned]                       | Not implemented as a Plasma Opus handoff                                                                                                                                  | M13.10 [#206](https://github.com/mikepadiernos/plasma-impresario/issues/206)                                                                                                                                               |
| [Notes and journal](#notes-and-journal)                               | ![Planned][planned]                       | Not implemented beyond a workspace's notes folder                                                                                                                         | M13.11 [#209](https://github.com/mikepadiernos/plasma-impresario/issues/209)–[#213](https://github.com/mikepadiernos/plasma-impresario/issues/213)                                                                         |
| [Actions, reminders and status](#actions-reminders-and-status)        | ![Planned][planned]                       | No shared contract; each app works on its own                                                                                                                             | M13.09 [#197](https://github.com/mikepadiernos/plasma-impresario/issues/197), [#201](https://github.com/mikepadiernos/plasma-impresario/issues/201), [#203](https://github.com/mikepadiernos/plasma-impresario/issues/203) |

## Plasma Opus features to use

The [Plasma Opus
roadmap](https://github.com/mikepadiernos/plasma-opus/blob/main/docs/ROADMAP.md)
and its [mail integration
notes](https://github.com/mikepadiernos/plasma-opus/blob/main/docs/integrations/plasma-impresario.md)
list the features below. As of 2026-11-29 every one of them is done on Plasma
Opus `main`; Plasma Opus records its own Plasma-session checks as pending
handoffs. Milestone numbers in the first column are Plasma Opus milestones and
unrelated to Plasma Impresario's; those in the Tracking column are Plasma
Impresario milestones, and every issue listed there is merged.

| Plasma Opus feature                                                                                                                                                                                                 | Use in Plasma Impresario                                                                                                           | Tracking                                                                                                                                                                                                                                                             |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| XDG portal file chooser (M27.01)                                                                                                                                                                                    | Its dialog opens files and attachments; the KDE dialog is the fallback                                                             | [M06.01](../ROADMAP.md#m06-desktop-integration-and-provider-support), [#101](https://github.com/mikepadiernos/plasma-impresario/issues/101)                                                                                                                          |
| Send files by email (M27.09, [plasma-opus#656](https://github.com/mikepadiernos/plasma-opus/issues/656))                                                                                                            | Start a draft with the files selected in the file manager                                                                          | [M06.03](../ROADMAP.md#m06-desktop-integration-and-provider-support), [#263](https://github.com/mikepadiernos/plasma-impresario/issues/263)                                                                                                                          |
| Drag files into the composer (M27.09, [plasma-opus#657](https://github.com/mikepadiernos/plasma-opus/issues/657))                                                                                                   | Attach dropped local and remote files; remote files are fetched through KIO                                                        | [M06.03](../ROADMAP.md#m06-desktop-integration-and-provider-support), [#265](https://github.com/mikepadiernos/plasma-impresario/issues/265)                                                                                                                          |
| `org.freedesktop.FileManager1` service (M27.01, [plasma-opus#279](https://github.com/mikepadiernos/plasma-opus/issues/279))                                                                                         | Show saved attachments in the file manager                                                                                         | [M06.03](../ROADMAP.md#m06-desktop-integration-and-provider-support), [#266](https://github.com/mikepadiernos/plasma-impresario/issues/266)                                                                                                                          |
| Default file manager registration (M27.01)                                                                                                                                                                          | Folders opened through KIO use Plasma Opus when it is the default; no change needed                                                | None                                                                                                                                                                                                                                                                 |
| KDE Online Accounts (M27.06) and Nextcloud shares (M29)                                                                                                                                                             | Reuse the same Nextcloud identity and insert reviewed share links into drafts                                                      | [M12](../ROADMAP.md#m12-nextcloud-and-digital-asset-management), [#267](https://github.com/mikepadiernos/plasma-impresario/issues/267)                                                                                                                               |
| Workspaces (M15) and Plasma Activities (M27.01, [plasma-opus#387](https://github.com/mikepadiernos/plasma-opus/issues/387))                                                                                         | Follow the same Activities so mail and file workspaces switch together                                                             | [M08](../ROADMAP.md#m08-settings-and-workspace-configuration), [#48](https://github.com/mikepadiernos/plasma-impresario/issues/48)                                                                                                                                   |
| App-local themes and theme profiles (M17, M18)                                                                                                                                                                      | Import its theme or follow it, and export ours for it to import                                                                    | [M09](../ROADMAP.md#m09-themes-and-branding-foundation), [#268](https://github.com/mikepadiernos/plasma-impresario/issues/268)                                                                                                                                       |
| Yazi mode Vim navigation (M25), shortcut settings and hint panel (M31, [plasma-opus#234](https://github.com/mikepadiernos/plasma-opus/issues/234), [#235](https://github.com/mikepadiernos/plasma-opus/issues/235)) | Offer the same optional Vim mode, import or follow its keymap, and export ours                                                     | [M08](../ROADMAP.md#m08-settings-and-workspace-configuration), [#437](https://github.com/mikepadiernos/plasma-impresario/issues/437), [#438](https://github.com/mikepadiernos/plasma-impresario/issues/438)                                                          |
| Live and Baloo-indexed search (M09) and indexing status (M27.03, [plasma-opus#441](https://github.com/mikepadiernos/plasma-opus/issues/441))                                                                        | Find saved attachments and exported mail; word coverage notices the same way                                                       | [M05.06](../ROADMAP.md#m05-search-and-indexing), [#350](https://github.com/mikepadiernos/plasma-impresario/issues/350)                                                                                                                                               |
| Advanced search syntax and Search Results panel (M21) and search settings (M22)                                                                                                                                     | Align query syntax, the results panel and search settings                                                                          | [M05.02](../ROADMAP.md#m05-search-and-indexing), [#334](https://github.com/mikepadiernos/plasma-impresario/issues/334), [#348](https://github.com/mikepadiernos/plasma-impresario/issues/348), [#352](https://github.com/mikepadiernos/plasma-impresario/issues/352) |
| Mail file (`.eml`) preview (M27.09, [plasma-opus#658](https://github.com/mikepadiernos/plasma-opus/issues/658))                                                                                                     | Its preview opens the file with the registered application; it does not yet offer opening the message by Message-ID through `mid:` | [M05.06](../ROADMAP.md#m05-search-and-indexing), [#351](https://github.com/mikepadiernos/plasma-impresario/issues/351)                                                                                                                                               |

## Files and document handoff

Implemented in M06.01 and M06.03 of
[M06](../ROADMAP.md#m06-desktop-integration-and-provider-support)
([#101](https://github.com/mikepadiernos/plasma-impresario/issues/101),
[#263](https://github.com/mikepadiernos/plasma-impresario/issues/263),
[#265](https://github.com/mikepadiernos/plasma-impresario/issues/265),
[#266](https://github.com/mikepadiernos/plasma-impresario/issues/266)).

- **What:** Open, share or forward attachments and related documents through
  suitable desktop or companion applications.
- **How:** Use the desktop file workflow for local files and a verified
  companion interface for other handoffs. Show the selected files,
  destination, progress and errors before completing an action.
- **File open dialog:** Request file and attachment selection through the XDG
  portal file chooser. When Plasma Opus serves the portal, its dialog is used;
  otherwise the standard KDE dialog appears. The chosen files, cancellation and
  errors behave the same in both cases.
- **Recommendations:** Treat attachments as untrusted and require explicit
  sharing. Explain permissions and link visibility; do not claim a file was
  shared if upload or handoff failed.
- **Today:** Files open through the portal file chooser, falling back to the
  KDE dialog. **Show in Folder** after saving calls
  `org.freedesktop.FileManager1`. A draft starts with files handed over in a
  `mailto:` URL or with `--attach`, and the composer attaches dropped local
  files and fetches remote ones through KIO; see
  [Portal file chooser](../CAVEATS.md#portal-file-chooser).
- **Verify:** Test cancellation, unavailable applications, denied permissions,
  incomplete downloads and failed uploads with isolated files. Open files with
  and without Plasma Opus serving the portal file chooser.

## Search and indexing

Implemented in [M05](../ROADMAP.md#m05-search-and-indexing)
([#350](https://github.com/mikepadiernos/plasma-impresario/issues/350),
[#351](https://github.com/mikepadiernos/plasma-impresario/issues/351),
[#352](https://github.com/mikepadiernos/plasma-impresario/issues/352)), with
the opt-in KRunner provider in M06.01 and search settings in M08.

- **What:** Find mail-related files with Plasma Opus and Baloo, open a message
  from outside the app by its Message-ID, and keep search behavior familiar
  across both apps.
- **How:** Open KIO `baloosearch:` URLs in the default file manager to find
  saved attachments and exported messages, and register a `mid:` URL handler
  (RFC 2392) and command-line option that opens a message by Message-ID. Index
  mail in Plasma Impresario's own SQLite cache rather than Baloo; indexing mail
  in Baloo and a GraphQL layer are
  [rejected](kde-plasma.md#search-and-indexing). Follow the Plasma Opus M21
  query syntax where it fits mail, and reuse its parser only if Plasma Opus
  publishes it as a library.
- **Recommendations:** Keep search fully functional without Plasma Opus. Never
  send message content to Baloo. Distinguish configured index scope from
  confirmed coverage, as Plasma Opus M27.03 does, and explain when Baloo file
  indexing is off or excludes the save location, offering a live search
  instead. Validate Message-IDs and report messages that cannot be found.
- **Today:** **Find Saved Files…** opens `baloosearch:` and `filenamesearch:`
  URLs in the default file manager, which is Plasma Opus when it is the
  default, and words its notices as Plasma Opus does, saying what File Search
  is set to index. A `mid:` URL or `--message-id` opens a message by its
  Message-ID; the Plasma Opus `.eml` preview does not offer that action yet.
  The query syntax follows Plasma Opus M21 where it fits mail and reads its
  `content:`, `contents:` and `tags:`; its parser is built into Plasma Opus
  rather than published, so it is not reused. The
  [features list](../FEATURES.md#searching-and-saved-searches) gives the shared and
  mail-only terms.
- **Verify:** Test with Baloo indexing on, off and excluding the save location,
  with and without Plasma Opus as the default file manager, and with found,
  missing and malformed Message-IDs, using isolated files and synthetic
  messages.

## Workspaces and Plasma Activities

Implemented in [M08](../ROADMAP.md#m08-settings-and-workspace-configuration)
([#48](https://github.com/mikepadiernos/plasma-impresario/issues/48)).

- **What:** Attach email accounts to workspaces and thereby to the matching
  Plasma Activities, so mail and file workspaces switch together.
- **How:** Provide settings to manage the account-to-workspace association and
  use verified workspace and Activity context to restore the relevant view.
  Keep account identity and authorization separate from the workspace mapping.
  Coordinate with Plasma Opus workspaces through Plasma Activities rather than
  by reading its workspace configuration.
- **Recommendations:** Make the active context and any filtering visible.
  Changing an Activity must not silently delete, move or modify mail; do not
  assume a workspace is an account or that every account belongs to one.
  Define behavior for unassigned accounts and unavailable context services.
- **Today:** **Workspaces** in the settings group accounts, a notes folder and
  a Plasma Activity read from the Activity Manager over D-Bus, and the window
  can follow the current Activity. Contacts are not yet scoped to a workspace;
  see [Settings and workspaces](../CAVEATS.md#settings-and-workspaces).
  Cross-app workspace behavior is planned in M13.11
  ([#212](https://github.com/mikepadiernos/plasma-impresario/issues/212)).
- **Verify:** Switch and restore contexts, edit or remove associations, and
  test unavailable services without leaking account data between contexts.

## Themes and appearance

Implemented in [M09](../ROADMAP.md#m09-themes-and-branding-foundation)
([#268](https://github.com/mikepadiernos/plasma-impresario/issues/268)). The
token list, profile format, validation limits and fallbacks are defined in the
[shared design system](plasma-opus-design-system.md); this section covers only
the user-facing workflow.

- **What:** Carry theme settings over between Plasma Impresario and Plasma
  Opus in both directions, so both apps can share one look without changing
  the desktop's global appearance.
- **How:** Exchange versioned theme profile files; neither app writes the
  other's configuration. Plasma Impresario imports a Plasma Opus profile once
  or keeps following it when it changes, and exports its own profile for
  Plasma Opus to import. The choice is stored in KConfig.
- **Recommendations:** Follow the active Plasma color scheme by default and
  keep applying a shared theme opt-in, previewable and reversible. Keep the
  current appearance when a profile is missing, invalid or unsupported, as
  the [fallback rules](plasma-opus-design-system.md#fallback-behavior)
  describe.
- **Today:** The **Profiles** tab of the **Theme** settings imports a Plasma
  Opus profile with **Import…** or keeps following its file with **Follow
  File…**. **Export…** with **Export for Plasma Opus** writes the current
  options in Plasma Opus's format, which Plasma Opus needs to read the file.
  Applying a profile previews first and **Reset to Plasma Defaults** undoes
  it; see the [caveat](../CAVEATS.md#themes-and-appearance). The spacing scale
  (50 to 200 percent of Plasma's widget style, default 100), accent color,
  corner radius and divider options already match Plasma Opus and travel in
  profiles.
- **Planned:** M13.02
  ([#487](https://github.com/mikepadiernos/plasma-impresario/issues/487),
  Backlog) keeps spacing, accent color, corner radius and divider style in
  step with Plasma Opus and can optionally follow its theme profile, falling
  back to Plasma without it.
- **Verify:** Test import, export, following changes, invalid and missing
  profiles, and use without Plasma Opus installed, with isolated
  configuration. A round trip between the two repositories is not yet
  verified; see the
  [shared design system](plasma-opus-design-system.md#verification).

## Vim mode and shortcuts

Implemented in [M08](../ROADMAP.md#m08-settings-and-workspace-configuration)
([#437](https://github.com/mikepadiernos/plasma-impresario/issues/437),
[#438](https://github.com/mikepadiernos/plasma-impresario/issues/438)).

- **What:** Offer the same optional Vim mode as Plasma Opus and sync its
  settings in both directions, so keyboard navigation behaves the same in both
  apps.
- **How:** Plasma Opus offers Vim-style movement in its M25 Yazi mode and Vim
  mode settings, a which-key style hint panel and shortcut import and export
  in its M31; its
  [integration notes](https://github.com/mikepadiernos/plasma-opus/blob/main/docs/integrations/plasma-impresario.md#share-vim-mode-and-shortcuts)
  describe the same sync from its side. Both apps exchange a versioned keymap
  profile covering Vim mode enablement, the hint panel's enablement and delay,
  the leader key and bindings for shared actions such as movement, search,
  selection, panes and tabs; mail-only and file-only actions stay app-local.
  Exchange profiles through files; neither app writes the other's
  configuration.
- **Recommendations:** Keep Vim mode off by default and syncing opt-in, with a
  conflict preview and a way to revert. Never intercept typing in the
  composer, search fields or other text inputs, and keep confirmations and
  undo for destructive actions. Validate profiles, ignore unknown actions and
  never execute commands from imported files. Without Plasma Opus, keep the
  local settings.
- **Today:** Vim mode is off by default. **Keyboard** in the settings exports
  a versioned JSON profile, imports one with a preview and **Undo Import**,
  and can follow a profile file as it changes. Mail-only commands stay
  app-local. Vim bindings are kept in KConfig rather than as KDE shortcut
  actions; see
  [Vim mode and shared shortcuts](../CAVEATS.md#vim-mode-and-shared-shortcuts).
- **Verify:** Test import, export, following changes, conflicts with existing
  single-key shortcuts, invalid and missing profiles, text-input pass-through,
  and use without Plasma Opus installed, with isolated configuration.

## Calendar and scheduling

![Planned][planned] in M13.10
([#204](https://github.com/mikepadiernos/plasma-impresario/issues/204)–[#208](https://github.com/mikepadiernos/plasma-impresario/issues/208),
Backlog); the user-facing handoff contract is M13.09
([#203](https://github.com/mikepadiernos/plasma-impresario/issues/203)).

- **What:** Create or update an event from a message, review meeting context
  and consult availability when the calendar service supports it.
- **How:** Offer an explicit action that passes selected message context to a
  calendar integration. Let the user review the target calendar, title, time,
  time zone, attendees and any copied message content before saving.
- **Recommendations:** Avoid automatically creating events or exposing message
  contents. Show unavailable calendars, permission errors, time-zone ambiguity
  and conflicts without changing the original message.
- **Verify:** Exercise cancellation, unavailable services, denied access,
  conflicting events and event creation with isolated data.

## Contacts and address books

![Planned][planned] in M13.10
([#206](https://github.com/mikepadiernos/plasma-impresario/issues/206),
[#207](https://github.com/mikepadiernos/plasma-impresario/issues/207),
Backlog).

- **What:** Find or open a sender or recipient, create a contact and reuse
  addresses when composing.
- **How:** Use an available address-book provider or a verified companion
  interface. Pass only the selected address and fields needed for the action;
  let users choose the destination address book and review edits.
- **Recommendations:** Distinguish duplicate contacts and account-specific
  sources. Do not silently upload address data or assume every provider is
  writable.
- **Verify:** Test duplicate matches, read-only sources, missing contacts,
  denied access and a provider becoming unavailable.

## Notes and journal

![Planned][planned] in M13.11
([#209](https://github.com/mikepadiernos/plasma-impresario/issues/209)–[#213](https://github.com/mikepadiernos/plasma-impresario/issues/213),
Backlog).

- **What:** Capture selected message text or a follow-up as a note or journal
  entry without losing the mail context.
- **How:** Provide an explicit capture action with a preview, destination and
  editable content. Where supported, include a stable reference back to the
  source message rather than copying the whole message by default.
- **Recommendations:** Make copied content and destination visible before
  saving. If a link cannot be resolved later, explain the failure rather than
  exposing unrelated mail or treating the link as a durable backup.
- **Verify:** Check cancellation, permission failures, deleted or moved source
  messages and recovery of unsaved note content.

## Actions, reminders and status

![Planned][planned] in M13.09
([#197](https://github.com/mikepadiernos/plasma-impresario/issues/197),
[#201](https://github.com/mikepadiernos/plasma-impresario/issues/201),
[#203](https://github.com/mikepadiernos/plasma-impresario/issues/203),
Backlog).

- **What:** Keep shared actions such as Open, Share, Save, Schedule and Add
  contact consistent; coordinate reminders and unread status without noise.
- **How:** Map each action to the appropriate available service and keep its
  account and message context explicit. Apply user notification preferences
  and group repetitive status updates.
- **Recommendations:** Keep sync and delivery failures visible in the mail
  client even when companion status surfaces are unavailable. Avoid
  duplicating reminders or sending message previews to another app without
  user control.
- **Verify:** Exercise missing services, disabled notifications, duplicate
  events, account switching and action failures.

[needs-verification]: https://img.shields.io/badge/Needs_verification-0969da
[planned]: https://img.shields.io/badge/Planned-6e7781
