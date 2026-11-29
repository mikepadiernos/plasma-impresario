# Reading, composition, and attachments refinement

**[Documentation](../README.md)** ·
**[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Refinements](README.md)** ·
**[Previous:
Mail organization and triage](03-mail-organization-and-triage.md)** ·
**[Next: Search, sorting, and automation](05-search-sorting-and-automation.md)**

This page is the source of truth for the M13.05 plan: its goal, acceptance
criteria and current baseline. The [roadmap](../ROADMAP.md#m13-refinements)
owns the item list and the
[project board](https://github.com/users/mikepadiernos/projects/4) owns status;
statuses are as of 2026-11-29.

Legend: ![Backlog][backlog] on the project board, not started ·
![Review][review] implemented, awaiting review · ![Merged][merged] merged
into `main`

| Roadmap subsection                                                             | Parent issue                                                        | Board               | Items        |
| ------------------------------------------------------------------------------ | ------------------------------------------------------------------- | ------------------- | ------------ |
| [M13.05: Reading, composition, and attachments](../ROADMAP.md#m13-refinements) | [#24](https://github.com/mikepadiernos/plasma-impresario/issues/24) | ![Backlog][backlog] | 6, none done |

## Goal

Refine message rendering, conversation navigation, compose and reply flows,
drafts, attachment handling and editor usability so that reading and writing
survive interruptions and attachment actions stay safe and understandable.

## Acceptance criteria

- Read and compose workflows remain usable through interruptions and retries.
- Draft data and attachments survive disruption without being silently lost.
- Message rendering remains readable and keyboard-accessible.
- Attachment actions and error states are understandable and safe.

## Current baseline

No M13.05 work has started. The reading and writing features it refines:

- **Reading:** reading and conversation flow were built in M04, which is
  merged into `main`. The Related Messages and Message Details panels still
  have open limitations; see
  [Caveats: related messages and message details panels](../CAVEATS.md#related-messages-and-message-details-panels)
  ([#264](https://github.com/mikepadiernos/plasma-impresario/issues/264),
  ![Review][review]).
- **Drafts:** the composer saves a draft automatically every 30 seconds. The
  **Save Draft?** prompt warns that attachments are not saved with the draft.
- **Menus and toolbars:** the [reading pane](menus/reading-pane-context-menu.md),
  [attachment](menus/attachment-context-menu.md) and
  [compose](menus/compose-context-menu.md) menus and the
  [reading pane](toolbars/reading-pane-toolbar.md),
  [compose](toolbars/compose-toolbar.md) and
  [attachment](toolbars/attachment-toolbar.md) toolbars record what exists
  today.

Nothing has been checked in a real Plasma session; that is
[M14: Real Plasma session verification](../ROADMAP.md#m14-real-plasma-session-verification)
([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319),
![Defined][defined]).

## Refinements

Every issue below is open and in the board's Backlog.

| Refinement                                                                                                                    | Issue                                                                 |
| ----------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------- |
| Refine message rendering, conversation navigation, compose and reply flows, drafts, attachment handling, and editor usability | [#170](https://github.com/mikepadiernos/plasma-impresario/issues/170) |
| Preserve draft content and attachments across interruptions and clearly report send failures                                  | [#171](https://github.com/mikepadiernos/plasma-impresario/issues/171) |
| Improve conversation navigation, message metadata, quoted text readability, and keyboard access to reading actions            | [#172](https://github.com/mikepadiernos/plasma-impresario/issues/172) |
| Provide clear attachment loading, size, download, open, and error states; request confirmation for risky actions              | [#173](https://github.com/mikepadiernos/plasma-impresario/issues/173) |
| Validate reply, reply-all, and forward behavior, including recipient visibility and attachment handling                       | [#174](https://github.com/mikepadiernos/plasma-impresario/issues/174) |
| Prevent delayed message or attachment results from replacing the current view after selection changes or cancellation         | [#175](https://github.com/mikepadiernos/plasma-impresario/issues/175) |

## Related caveats and issues

| Caveat                                                                                                   | Issue                                                                 | Board               |
| -------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------- | ------------------- |
| [Related messages and message details panels](../CAVEATS.md#related-messages-and-message-details-panels) | [#264](https://github.com/mikepadiernos/plasma-impresario/issues/264) | ![Review][review]   |
| [Reader actions](../CAVEATS.md#reader-actions)                                                           | [#445](https://github.com/mikepadiernos/plasma-impresario/issues/445) | ![Backlog][backlog] |
| [Composing and sending](../CAVEATS.md#composing-and-sending)                                             | [#450](https://github.com/mikepadiernos/plasma-impresario/issues/450) | ![Backlog][backlog] |
| [Persistent outbox](../CAVEATS.md#persistent-outbox)                                                     | [#508](https://github.com/mikepadiernos/plasma-impresario/issues/508) | ![Backlog][backlog] |
| [Loading on demand](../CAVEATS.md#loading-on-demand)                                                     | [#444](https://github.com/mikepadiernos/plasma-impresario/issues/444) | ![Merged][merged]   |
| [Outgoing headers and Bcc](../CAVEATS.md#outgoing-headers-and-bcc)                                       | [#459](https://github.com/mikepadiernos/plasma-impresario/issues/459) | ![Merged][merged]   |
| [Saving unsent messages at session end](../CAVEATS.md#saving-unsent-messages-at-session-end)             | [#468](https://github.com/mikepadiernos/plasma-impresario/issues/468) | ![Backlog][backlog] |

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[defined]: https://img.shields.io/badge/Defined-57606a
[merged]: https://img.shields.io/badge/Merged-8250df
[review]: https://img.shields.io/badge/Review-2f81f7
