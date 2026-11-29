# Search, sorting, and automation refinement

**[Documentation](../README.md)** ·
**[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Refinements](README.md)** ·
**[Previous: Reading, composition,
and attachments](04-reading-composition-and-attachments.md)** ·
**[Next: Security and privacy](06-security-and-privacy.md)**

This page is the source of truth for the M13.06 plan: its goal, acceptance
criteria and current baseline. The [roadmap](../ROADMAP.md#m13-refinements)
owns the item list and the
[project board](https://github.com/users/mikepadiernos/projects/4) owns status;
statuses are as of 2026-11-29.

Legend: ![Backlog][backlog] on the project board, not started ·
![Merged][merged] merged into `main`

| Roadmap subsection                                                       | Parent issue                                                        | Board               | Items        |
| ------------------------------------------------------------------------ | ------------------------------------------------------------------- | ------------------- | ------------ |
| [M13.06: Search, sorting, and automation](../ROADMAP.md#m13-refinements) | [#25](https://github.com/mikepadiernos/plasma-impresario/issues/25) | ![Backlog][backlog] | 5, none done |

## Goal

Refine search, saved filters, sorting, threading and mail rules so that results
stay predictable as folders change, rules can be inspected before they act, and
search or automation gaps are stated rather than failing silently.

## Acceptance criteria

- Search and filter behavior remain predictable as folders update.
- Sorting and threading remain stable and navigable across live message changes.
- Rules are understandable, inspectable, and safe before they act on mail.
- Unsupported automation or search gaps are clearly communicated instead of
  silently failing.

## Current baseline

No M13.06 work has started. Search and indexing were built in
[M05](../ROADMAP.md#m05-search-and-indexing)
([#324](https://github.com/mikepadiernos/plasma-impresario/issues/324),
![Merged][merged]). The features this subsection refines:

- **Quick search:** the message list's search field (<kbd>/</kbd>) with fuzzy
  search, field selection, per-account saved searches and an optional raw
  IMAP query. See the [message list toolbar](toolbars/message-list-toolbar.md).
- **Search tools:** **Mailbox › Find…** (<kbd>Ctrl</kbd>+<kbd>F</kbd>),
  **Mailbox › Search Builder…** (<kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>B</kbd>),
  saved search folders (`SavedSearchFolders`) and the offline search index
  (**Application › Offline Search Index…**, `SearchIndexDialog`).
- **Scope and facets:** **Search In** covers the current folder, selected
  folders, the current account or all accounts. **View › Filter › Narrow
  Results** and the **Narrow** button offer account, folder, sender, date,
  attachment and tag facets.
- **Filters, sorting and grouping:** Unread, Flagged and With Attachments
  filters, the **Mailbox › Sorting** menu and **View › Group By**.
- **Mail rules:** **Application › Mail Rules…** opens the rules list
  (`RulesDialog`, `RuleEditDialog`), and **Mailbox › Create Rule from
  Search…** starts a rule from the current search. `MailAutomation` applies
  them.

Nothing has been checked in a real Plasma session; that is
[M14: Real Plasma session verification](../ROADMAP.md#m14-real-plasma-session-verification)
([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319),
![Defined][defined]).

## Refinements

Every issue below is open and in the board's Backlog.

| Refinement                                                                                                                                     | Issue                                                                 |
| ---------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------- |
| Refine search, saved filters, sorting, threading, and existing rules; define refinement criteria for potential tagging and advanced automation | [#176](https://github.com/mikepadiernos/plasma-impresario/issues/176) |
| Make account and folder search scope, active filters, and unsupported search capabilities explicit                                             | [#177](https://github.com/mikepadiernos/plasma-impresario/issues/177) |
| Keep sort and thread order stable as messages arrive and preserve navigation context when filters change                                       | [#178](https://github.com/mikepadiernos/plasma-impresario/issues/178) |
| Allow users to inspect rule order and test matches before applying potentially destructive actions                                             | [#179](https://github.com/mikepadiernos/plasma-impresario/issues/179) |
| Define how potential tags and advanced automation would interact with folders, search, and existing rules                                      | [#180](https://github.com/mikepadiernos/plasma-impresario/issues/180) |

## Related caveats and issues

| Caveat                                       | Issue                                                                 | Board               |
| -------------------------------------------- | --------------------------------------------------------------------- | ------------------- |
| [Search](../CAVEATS.md#search)               | [#454](https://github.com/mikepadiernos/plasma-impresario/issues/454) | ![Backlog][backlog] |
| [Mail rules](../CAVEATS.md#mail-rules)       | [#491](https://github.com/mikepadiernos/plasma-impresario/issues/491) | ![Backlog][backlog] |
| [Conversations](../CAVEATS.md#conversations) | [#449](https://github.com/mikepadiernos/plasma-impresario/issues/449) | ![Backlog][backlog] |

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[defined]: https://img.shields.io/badge/Defined-57606a
[merged]: https://img.shields.io/badge/Merged-8250df
