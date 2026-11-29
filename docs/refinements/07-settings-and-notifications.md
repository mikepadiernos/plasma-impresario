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
statuses are as of 2026-11-29.

Legend: ![Backlog][backlog] on the project board, not started ·
![Merged][merged] merged into `main`

| Roadmap subsection                                                  | Parent issue                                                        | Board               | Items        |
| ------------------------------------------------------------------- | ------------------------------------------------------------------- | ------------------- | ------------ |
| [M13.08: Settings and notifications](../ROADMAP.md#m13-refinements) | [#27](https://github.com/mikepadiernos/plasma-impresario/issues/27) | ![Backlog][backlog] | 9, none done |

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

No M13.08 work has started. Settings and workspace configuration were built in
[M08](../ROADMAP.md#m08-settings-and-workspace-configuration)
([#9](https://github.com/mikepadiernos/plasma-impresario/issues/9),
![Merged][merged]). The features this subsection refines:

- **Settings:** **Application › Settings…** (`SettingsDialog`, with appearance
  in `ThemeGroup`) and **Application › Account Settings…**, also on each
  account's header menu.
- **Notifications:** **Application › Configure Notifications…** configures the
  `accountNeedsAttention`, `newMail` and `automationProblem` events. Each
  folder has **Mailbox › Notify About New Mail**. When a background account
  needs attention, the notification offers **Open Account** and, where
  relevant, **Sign In**.
- **Background activity:** **Application › Activity…** (`ActivityDialog`)
  lists background work and its results.

Nothing has been checked in a real Plasma session; that is
[M14: Real Plasma session verification](../ROADMAP.md#m14-real-plasma-session-verification)
([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319),
![Defined][defined]).

## Refinements

Every issue below is open and in the board's Backlog.

| Refinement                                                                                                                | Issue                                                                 |
| ------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------- |
| Refine settings organization, defaults, workspace preferences, notifications, status output, and background-task feedback | [#188](https://github.com/mikepadiernos/plasma-impresario/issues/188) |
| Make global, account, and folder settings distinguishable and explain inherited defaults                                  | [#189](https://github.com/mikepadiernos/plasma-impresario/issues/189) |
| Keep settings searchable and validate persistence, reset behavior, and unavailable integration states                     | [#190](https://github.com/mikepadiernos/plasma-impresario/issues/190) |
| Offer per-account and per-folder notification controls with privacy-conscious message previews                            | [#191](https://github.com/mikepadiernos/plasma-impresario/issues/191) |
| Surface sync, rule, and background-task failures with actionable details rather than silent status changes                | [#192](https://github.com/mikepadiernos/plasma-impresario/issues/192) |
| Explain Apply, OK, and Cancel behavior, including live previews and changes committed immediately by external dialogs     | [#193](https://github.com/mikepadiernos/plasma-impresario/issues/193) |
| Validate settings inline, explain unavailable options, and report save failures or conflicting external changes           | [#194](https://github.com/mikepadiernos/plasma-impresario/issues/194) |
| Confirm page-specific or global resets and distinguish app-owned settings from shared KDE data and credentials            | [#195](https://github.com/mikepadiernos/plasma-impresario/issues/195) |
| Keep settings search, keyboard navigation, and unsaved edits responsive while loading larger account or provider lists    | [#196](https://github.com/mikepadiernos/plasma-impresario/issues/196) |

## Related caveats and issues

| Caveat                                                                                   | Issue                                                                 | Board               |
| ---------------------------------------------------------------------------------------- | --------------------------------------------------------------------- | ------------------- |
| [Settings and workspaces](../CAVEATS.md#settings-and-workspaces)                         | [#496](https://github.com/mikepadiernos/plasma-impresario/issues/496) | ![Backlog][backlog] |
| [New mail notifications and activity](../CAVEATS.md#new-mail-notifications-and-activity) | [#492](https://github.com/mikepadiernos/plasma-impresario/issues/492) | ![Backlog][backlog] |

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[defined]: https://img.shields.io/badge/Defined-57606a
[merged]: https://img.shields.io/badge/Merged-8250df
