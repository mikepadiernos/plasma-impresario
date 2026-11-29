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
statuses are as of 2026-11-29.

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

No M13.09 work has started. Desktop integration and provider support were built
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
  support (`src/Gui/PlasmaActivities`) and **Mailbox › Find Saved Files…**.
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
