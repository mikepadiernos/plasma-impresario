# Notes, journal, and workspaces refinement

**[Documentation](../README.md)** ·
**[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Refinements](README.md)** ·
**[Previous: Calendar and contacts](09-calendar-and-contacts.md)**

This page is the source of truth for the M13.11 plan: its goal, acceptance
criteria and current baseline. The [roadmap](../ROADMAP.md#m13-refinements)
owns the item list and the
[project board](https://github.com/users/mikepadiernos/projects/4) owns status;
statuses are as of 2026-12-01.

Legend: ![Completed][completed] on the project board, criteria defined

| Roadmap subsection                                                      | Parent issue                                                        | Board                   | Items               |
| ----------------------------------------------------------------------- | ------------------------------------------------------------------- | ----------------------- | ------------------- |
| [M13.11: Notes, journal, and workspaces](../ROADMAP.md#m13-refinements) | [#30](https://github.com/mikepadiernos/plasma-impresario/issues/30) | ![Completed][completed] | 5, criteria defined |

## Goal

Define refinement criteria for notes, journal, editor and cross-app workspace
behavior, so that companion workflows stay optional, preserve the user's work
and context, and degrade gracefully when a companion app is unavailable.

## Acceptance criteria

- Companion workflows remain optional and gracefully degrade when unavailable.
- Notes and journal capture flows preserve context and recover user work
  reliably.
- Workspace context support remains understandable and privacy-aware.
- Cross-app handoff remains helpful without becoming fragile or invasive.

## Current baseline

No M13.11 implementation has started; the criteria below are defined. The related features that exist today:

- **Notes capture:** **Message › Save as Note** saves the message as a
  Markdown note in a notes folder. It exists in WebEngine builds and needs the
  `Integrations/MailToNotes` setting on and an existing folder set in
  `Integrations/NotesFolder`.
- **Workspaces:** Plasma Activities support (`src/Gui/PlasmaActivities.{h,cpp}`)
  and an optional Vim-style key mode (`src/Gui/VimMode.{h,cpp}`).

There is no journal, and no Plasma Opus editor or integration code exists in
`src/`. Nothing has been checked in a real Plasma session; that is
[M14: Real Plasma session verification](../ROADMAP.md#m14-real-plasma-session-verification)
([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319),
![Defined][defined]).

## Refinements

Every issue below is in the board's Completed column with its criteria in
[Refinement criteria](#refinement-criteria) below; the issues are closed as
completed.

| Refinement                                                                                                        | Issue                                                                 |
| ----------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------- |
| Define refinement criteria for potential notes, journal, the Plasma Opus editor, and cross-app workspace behavior | [#209](https://github.com/mikepadiernos/plasma-impresario/issues/209) |
| Define editor criteria for keyboard navigation, draft recovery, formatting consistency, and accessible text entry | [#210](https://github.com/mikepadiernos/plasma-impresario/issues/210) |
| Define note and journal criteria for search, organization, autosave feedback, and storage privacy                 | [#211](https://github.com/mikepadiernos/plasma-impresario/issues/211) |
| Specify potential workspace context switching, account boundaries, and state restoration across apps              | [#212](https://github.com/mikepadiernos/plasma-impresario/issues/212) |
| Define compatibility and failure expectations for sharing editor or workspace context with Plasma Opus            | [#213](https://github.com/mikepadiernos/plasma-impresario/issues/213) |

## Refinement criteria

A refinement is complete when its criteria are written here and reviewed.
Shipping the criteria is later work, tracked in
[TODO](../TODO.md#m13-refinements-handoff). Items marked "baseline unverified"
need a check in the code before they are built.

### #209 Scope of notes, journal, editor and workspaces

- Notes stay optional. Save as Note appears only when `Integrations/MailToNotes`
  is on and `Integrations/NotesFolder` names an existing directory.
- No journal ships under this refinement. A journal needs its own issue and
  criteria.
- No in-app Plasma Opus editor is added. Text editing stays in the composer and,
  when present, in Plasma Opus through the handoff defined by
  [M13.09 #201](08-desktop-services-and-assets.md#201-contract-for-context-permissions-and-the-unavailable-state).
- Workspace context follows Plasma Activities (`src/Gui/PlasmaActivities.{h,cpp}`).

### #210 Editor keyboard, draft recovery, formatting and text entry

- Every composer and note formatting control is reachable by keyboard and has an
  accessible name.
- An autosaved draft (`ComposeWidget::autoSaveDraft`, stored in the cache's
  `Drafts` folder) is offered again after a crash or restart, with a notice that
  a draft exists. Baseline unverified: the restart prompt.
- Switching between plain-text and HTML composing keeps the text.
- Errors and formatting are never shown by color alone.

### #211 Notes and journal search, organization, autosave feedback and storage privacy

- Saved notes are plain Markdown files in the chosen notes folder, readable
  without the app.
- The app creates note files with owner-only permissions. Baseline unverified.
- Autosave shows when the text was last saved. A failed save names the folder and
  the reason.
- Notes stay ordinary files, so the desktop's file search can find them. No notes
  index or organizer is added under this refinement.

### #212 Workspace context, account boundaries and state restoration

- A workspace switch restores view state only. It never changes the account a
  message is sent from.
- Each account's folders, drafts and notes stay within that account. A workspace
  switch never moves a message between accounts.
- Saved window state falls back to defaults when it is missing or invalid, and
  messages and drafts are left untouched.

### #213 Compatibility and failure when sharing with Plasma Opus

- Sharing uses only formats that already exist: theme profiles, folder color
  rules and search field names (`src/UiUtils/ThemeProfiles.h`,
  `src/UiUtils/FolderColors.h`, `src/UiUtils/SearchQuery.cpp`). A shared file
  holds only the options both apps understand.
- No live channel to Plasma Opus is opened. The baseline has no integration code.
- When Plasma Opus is missing or a shared file is unreadable, the app uses its own
  defaults, names the file it skipped, and keeps mail working.
- Plasma Opus's private settings are never read or changed.

## Related caveats and issues

| Caveat                                                                         | Issue                                                                 | Board               |
| ------------------------------------------------------------------------------ | --------------------------------------------------------------------- | ------------------- |
| [Settings and workspaces](../CAVEATS.md#settings-and-workspaces)               | [#496](https://github.com/mikepadiernos/plasma-impresario/issues/496) | ![Backlog][backlog] |
| [Messages to calendar and notes](../CAVEATS.md#messages-to-calendar-and-notes) | [#499](https://github.com/mikepadiernos/plasma-impresario/issues/499) | ![Backlog][backlog] |
| [Vim mode and shared shortcuts](../CAVEATS.md#vim-mode-and-shared-shortcuts)   | [#498](https://github.com/mikepadiernos/plasma-impresario/issues/498) | ![Backlog][backlog] |

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[completed]: https://img.shields.io/badge/Completed-2da44e
[defined]: https://img.shields.io/badge/Defined-57606a
