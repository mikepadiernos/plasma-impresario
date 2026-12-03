# Desktop, services, and assets refinement

**[Documentation](../README.md)** ·
**[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Refinements](README.md)** ·
**[Previous: Settings and notifications](07-settings-and-notifications.md)** ·
**[Next: Calendar and contacts](09-calendar-and-contacts.md)**

This page is the source of truth for the M13.09 plan: its goal, acceptance
criteria and current baseline. The [roadmap](../ROADMAP.md#m13-refinements)
owns the item list and the
[project board](https://github.com/users/mikepadiernos/projects/4) owns status;
statuses are as of 2026-12-01.

Legend: ![Backlog][backlog] on the project board, not started ·
![Merged][merged] merged into `main`

| Roadmap subsection                                                     | Parent issue                                                        | Board               | Items        |
| ---------------------------------------------------------------------- | ------------------------------------------------------------------- | ------------------- | ------------ |
| [M13.09: Desktop, services, and assets](../ROADMAP.md#m13-refinements) | [#28](https://github.com/mikepadiernos/plasma-impresario/issues/28) | ![Backlog][backlog] | 7, none done |

## Goal

Refine KDE and Plasma integration, provider behavior and Nextcloud asset
workflows so that the app behaves like a KDE-native client, degrades gracefully
when a service is unavailable, and keeps shared assets safe and
permission-aware.

## Acceptance criteria

- The app behaves like a KDE-native desktop client rather than a disconnected
  utility.
- Provider and asset workflows degrade gracefully when services are unavailable
  or restricted.
- Desktop file and notification conventions remain understandable and
  consistent.
- Shared and external assets remain safe, visible, and permission-aware.

## Current baseline

No M13.09 implementation has started. Criteria for #201 and #203 are defined
below. Desktop integration and provider support were built
in [M06](../ROADMAP.md#m06-desktop-integration-and-provider-support)
([#7](https://github.com/mikepadiernos/plasma-impresario/issues/7),
![Merged][merged]) and Nextcloud in
[M12](../ROADMAP.md#m12-nextcloud-and-digital-asset-management)
([#31](https://github.com/mikepadiernos/plasma-impresario/issues/31),
![Merged][merged]). The features this subsection refines:

- **Desktop:** KDE notifications and a system tray icon (see the
  [system tray context menu](menus/system-tray-context-menu.md)), Plasma
  widgets (`src/PlasmaWidgets`), a KRunner search provider
  (`src/Gui/plasma-runner-plasma-impresario.desktop`), Plasma Activities
  support (`src/Gui/PlasmaActivities.{h,cpp}`) and **Mailbox › Find Saved Files…**.
- **Nextcloud:** the client in `src/Nextcloud` with its dialogs,
  **Mailbox › Browse Nextcloud…**, the attachment menu's
  **Save to Nextcloud…** and the composer's **From Nextcloud…**, which attaches
  files or inserts share links.
- **Plasma Opus:** no Plasma Opus integration code exists in `src/`.

Nothing has been checked in a real Plasma session; that is
[M14: Real Plasma session verification](../ROADMAP.md#m14-real-plasma-session-verification)
([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319),
![Defined][defined]).

## Refinements

Every issue below is open and in the board's Backlog.

| Refinement                                                                                                                                                                                            | Issue                                                                 |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------- |
| Refine KDE and Plasma integration, provider behavior, and Nextcloud asset workflows; define refinement criteria for potential Plasma Opus integration                                                 | [#197](https://github.com/mikepadiernos/plasma-impresario/issues/197) |
| Verify Plasma theme, icons, notifications, file dialogs, and session behavior against desktop conventions                                                                                             | [#198](https://github.com/mikepadiernos/plasma-impresario/issues/198) |
| Explain provider authentication, capability differences, and recovery when access expires                                                                                                             | [#199](https://github.com/mikepadiernos/plasma-impresario/issues/199) |
| Make Nextcloud file access, shared-link visibility, upload progress, and permission failures clear before sending                                                                                     | [#200](https://github.com/mikepadiernos/plasma-impresario/issues/200) |
| Define a potential Plasma Opus integration contract for context, permissions, and behavior when the other app is unavailable                                                                          | [#201](https://github.com/mikepadiernos/plasma-impresario/issues/201) |
| Review mail integration with KDE Plasma services such as notifications, KIO, file handling, session integration, account storage, and desktop-level actions                                           | [#202](https://github.com/mikepadiernos/plasma-impresario/issues/202) |
| Define the user-facing contract for Plasma Opus-aware mail flows: calendar handoff, notes capture, contact lookup, workspace-aware context, and graceful fallback when a companion app is unavailable | [#203](https://github.com/mikepadiernos/plasma-impresario/issues/203) |

## Refinement criteria

This section defines the criteria for #201 and #203. The other refinements in
this milestone need implementation, a review, or a real Plasma session and stay
open; they are tracked in [TODO](../TODO.md#m13-refinements-handoff).

### #201 Contract for context, permissions and the unavailable state

- **Context:** the app passes a file path, a KIO URL, a theme profile or a search
  field name. It passes message text or credentials only when the user starts
  that action.
- **Permissions:** the app reads and writes only the shared formats listed in
  [M13.11 #213](10-notes-journal-and-workspaces.md#213-compatibility-and-failure-when-sharing-with-plasma-opus).
  It never reads or changes Plasma Opus's private settings.
- **Unavailable:** when Plasma Opus is not installed or not running, the handoff
  action is hidden or disabled with its reason. No error dialog appears, and mail
  keeps working.
- **Unknown fields:** a shared file keeps only the options both apps understand.
  Fields the app does not know are left out rather than rewritten.

### #203 User-facing contract for Plasma Opus-aware mail flows

Each flow has one entry point and one fallback. None of them blocks mail.

| Flow                   | Entry point                       | Companion                                                                                                                                  | Fallback                                  |
| ---------------------- | --------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------ | ----------------------------------------- |
| Calendar handoff       | **Message › Add to Calendar…**    | Desktop calendar app ([M13.10 #208](09-calendar-and-contacts.md#208-mail-to-event-and-contact-to-compose-context))                         | Menu item hidden, as today                |
| Notes capture          | **Message › Save as Note**        | Notes folder ([M13.11 #209](10-notes-journal-and-workspaces.md#209-scope-of-notes-journal-editor-and-workspaces))                          | Menu item hidden when the setting is off  |
| Contact lookup         | Contact panel and **Write Email** | Address book ([M13.10 #206](09-calendar-and-contacts.md#206-contact-search-recipients-duplicates-and-account-sources))                     | Panel names the unavailable source        |
| Workspace context      | Plasma Activities                 | Plasma Activities ([M13.11 #212](10-notes-journal-and-workspaces.md#212-workspace-context-account-boundaries-and-state-restoration))       | App works without activities              |
| Theme and folder color | Settings › Appearance             | Shared Plasma Opus formats ([M13.11 #213](10-notes-journal-and-workspaces.md#213-compatibility-and-failure-when-sharing-with-plasma-opus)) | App defaults, with the skipped file named |

## Related caveats and issues

| Caveat                                                                                 | Issue                                                                 | Board               |
| -------------------------------------------------------------------------------------- | --------------------------------------------------------------------- | ------------------- |
| [Desktop integration](../CAVEATS.md#desktop-integration)                               | [#457](https://github.com/mikepadiernos/plasma-impresario/issues/457) | ![Backlog][backlog] |
| [Nextcloud files and share links](../CAVEATS.md#nextcloud-files-and-share-links)       | [#515](https://github.com/mikepadiernos/plasma-impresario/issues/515) | ![Backlog][backlog] |
| [Plasma Search mail](../CAVEATS.md#plasma-search-mail)                                 | [#463](https://github.com/mikepadiernos/plasma-impresario/issues/463) | ![Backlog][backlog] |
| [Plasma widgets](../CAVEATS.md#plasma-widgets)                                         | [#477](https://github.com/mikepadiernos/plasma-impresario/issues/477) | ![Backlog][backlog] |
| [Unread count on the task manager](../CAVEATS.md#unread-count-on-the-task-manager)     | [#471](https://github.com/mikepadiernos/plasma-impresario/issues/471) | ![Backlog][backlog] |
| [Portal file chooser](../CAVEATS.md#portal-file-chooser)                               | [#470](https://github.com/mikepadiernos/plasma-impresario/issues/470) | ![Backlog][backlog] |
| [Saved files in the file manager](../CAVEATS.md#saved-files-in-the-file-manager)       | [#460](https://github.com/mikepadiernos/plasma-impresario/issues/460) | ![Backlog][backlog] |
| [Files handed over by file managers](../CAVEATS.md#files-handed-over-by-file-managers) | [#461](https://github.com/mikepadiernos/plasma-impresario/issues/461) | ![Backlog][backlog] |
| [Files fetched from other computers](../CAVEATS.md#files-fetched-from-other-computers) | [#462](https://github.com/mikepadiernos/plasma-impresario/issues/462) | ![Backlog][backlog] |

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[defined]: https://img.shields.io/badge/Defined-57606a
[merged]: https://img.shields.io/badge/Merged-8250df
