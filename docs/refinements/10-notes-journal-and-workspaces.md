# Notes, journal, and workspaces refinement

**[Documentation](../README.md)** ·
**[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Refinements](README.md)** ·
**[Previous: Calendar and contacts](09-calendar-and-contacts.md)**

This page is the source of truth for the M13.11 plan: its goal, acceptance
criteria and current baseline. The [roadmap](../ROADMAP.md#m13-refinements)
owns the item list and the
[project board](https://github.com/users/mikepadiernos/projects/4) owns status;
statuses are as of 2026-11-29.

Legend: ![Backlog][backlog] on the project board, not started

| Roadmap subsection                                                      | Parent issue                                                        | Board               | Items        |
| ----------------------------------------------------------------------- | ------------------------------------------------------------------- | ------------------- | ------------ |
| [M13.11: Notes, journal, and workspaces](../ROADMAP.md#m13-refinements) | [#30](https://github.com/mikepadiernos/plasma-impresario/issues/30) | ![Backlog][backlog] | 5, none done |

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

No M13.11 work has started. The related features that exist today:

- **Notes capture:** **Message › Save as Note** saves the message as a
  Markdown note in a notes folder. It exists in WebEngine builds and needs the
  `Integrations/MailToNotes` setting on and an existing folder set in
  `Integrations/NotesFolder`.
- **Workspaces:** Plasma Activities support (`src/Gui/PlasmaActivities`)
  and an optional Vim-style key mode (`src/Gui/VimMode`).

There is no journal, and no Plasma Opus editor or integration code exists in
`src/`. Nothing has been checked in a real Plasma session; that is
[M14: Real Plasma session verification](../ROADMAP.md#m14-real-plasma-session-verification)
([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319),
![Defined][defined]).

## Refinements

Every issue below is open and in the board's Backlog.

| Refinement                                                                                                        | Issue                                                                 |
| ----------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------- |
| Define refinement criteria for potential notes, journal, the Plasma Opus editor, and cross-app workspace behavior | [#209](https://github.com/mikepadiernos/plasma-impresario/issues/209) |
| Define editor criteria for keyboard navigation, draft recovery, formatting consistency, and accessible text entry | [#210](https://github.com/mikepadiernos/plasma-impresario/issues/210) |
| Define note and journal criteria for search, organization, autosave feedback, and storage privacy                 | [#211](https://github.com/mikepadiernos/plasma-impresario/issues/211) |
| Specify potential workspace context switching, account boundaries, and state restoration across apps              | [#212](https://github.com/mikepadiernos/plasma-impresario/issues/212) |
| Define compatibility and failure expectations for sharing editor or workspace context with Plasma Opus            | [#213](https://github.com/mikepadiernos/plasma-impresario/issues/213) |

## Related caveats and issues

| Caveat                                                                         | Issue                                                                 | Board               |
| ------------------------------------------------------------------------------ | --------------------------------------------------------------------- | ------------------- |
| [Settings and workspaces](../CAVEATS.md#settings-and-workspaces)               | [#496](https://github.com/mikepadiernos/plasma-impresario/issues/496) | ![Backlog][backlog] |
| [Messages to calendar and notes](../CAVEATS.md#messages-to-calendar-and-notes) | [#499](https://github.com/mikepadiernos/plasma-impresario/issues/499) | ![Backlog][backlog] |
| [Vim mode and shared shortcuts](../CAVEATS.md#vim-mode-and-shared-shortcuts)   | [#498](https://github.com/mikepadiernos/plasma-impresario/issues/498) | ![Backlog][backlog] |

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[defined]: https://img.shields.io/badge/Defined-57606a
