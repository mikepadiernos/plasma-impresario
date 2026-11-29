# Accounts, sync, and storage refinement

**[Documentation](../README.md)** ·
**[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Refinements](README.md)** ·
**[Previous: Shell and interaction](01-shell-and-interaction.md)** ·
**[Next: Mail organization and triage](03-mail-organization-and-triage.md)**

This page is the source of truth for the M13.03 plan: its goal, acceptance
criteria and current baseline. The [roadmap](../ROADMAP.md#m13-refinements)
owns the item list and the
[project board](https://github.com/users/mikepadiernos/projects/4) owns status;
statuses are as of 2026-11-29.

Legend: ![Backlog][backlog] on the project board, not started ·
![Review][review] implemented, awaiting review · ![Merged][merged] merged
into `main`

| Roadmap subsection                                                   | Parent issue                                                        | Board               | Items        |
| -------------------------------------------------------------------- | ------------------------------------------------------------------- | ------------------- | ------------ |
| [M13.03: Accounts, sync, and storage](../ROADMAP.md#m13-refinements) | [#22](https://github.com/mikepadiernos/plasma-impresario/issues/22) | ![Backlog][backlog] | 8, none done |

## Goal

Refine account setup, authentication, provider compatibility, folder sync,
offline recovery and storage feedback so that account problems are
understandable and recoverable and local changes are never silently lost.

## Acceptance criteria

- Account errors are understandable and recoverable.
- Sync state remains visible and actionable during reconnect, retry, and offline
  transitions.
- Local changes survive interruptions without silent loss or unsupported
  rollback.
- Storage and cache behavior remain explainable to users managing large
  accounts.

## Current baseline

No M13.03 work has started. The account handling it refines:

- **Multiple accounts:** built in M02. With two or more accounts, the folder
  sidebar shows a **Unified Inbox** row and a header for each account with its
  name and Inbox unread count. <kbd>Up</kbd> and <kbd>Down</kbd> move between
  them, and <kbd>Return</kbd> or <kbd>Enter</kbd> activates one. The toolbar
  account switcher has been hidden since commit 44d78c4a.
- **Account menu:** each account header has **Account Settings…**,
  **Rename Account…**, **Sign In…** (OAuth accounts only) and
  **Remove Account…**, which is disabled while only one account exists. See
  [Account context menu](menus/account-tree-context-menu.md).
- **Switching:** **Switch to Next Account** and **Switch to Previous Account**
  use <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>PgDown</kbd> and
  <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>PgUp</kbd>.
- **Protocols and sign-in:** IMAP and SMTP accounts, plus POP3 (`src/Pop3`),
  JMAP (`src/Jmap`) and OAuth sign-in (`src/OAuth`). Their limits are in the
  caveats below.

The limitations once recorded in
[Caveats: multiple accounts](../CAVEATS.md#multiple-accounts)
([#262](https://github.com/mikepadiernos/plasma-impresario/issues/262),
![Merged][merged]) are resolved and the caveat issue is closed. Nothing has
been checked in a real Plasma session; that is
[M14: Real Plasma session verification](../ROADMAP.md#m14-real-plasma-session-verification)
([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319),
![Defined][defined]). Microsoft accounts and Exchange are
[M15](../ROADMAP.md#m15-microsoft-accounts-and-exchange)
([#388](https://github.com/mikepadiernos/plasma-impresario/issues/388),
![Backlog][backlog]).

## Refinements

Every issue below is open and in the board's Backlog.

| Refinement                                                                                                        | Issue                                                                 |
| ----------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------- |
| Refine account setup, authentication, provider compatibility, folder sync, offline recovery, and storage feedback | [#158](https://github.com/mikepadiernos/plasma-impresario/issues/158) |
| Clarify account setup errors, authentication renewal, certificate failures, and provider-specific limitations     | [#159](https://github.com/mikepadiernos/plasma-impresario/issues/159) |
| Show per-account sync progress, last successful sync, offline state, and actionable retry options                 | [#160](https://github.com/mikepadiernos/plasma-impresario/issues/160) |
| Preserve local changes during interruptions and make conflicts or unsent changes visible before recovery          | [#161](https://github.com/mikepadiernos/plasma-impresario/issues/161) |
| Explain local cache usage and allow users to manage storage without deleting server messages unintentionally      | [#162](https://github.com/mikepadiernos/plasma-impresario/issues/162) |
| Check new or changed account settings by signing in to IMAP and SMTP before saving, and explain failures by stage | [#382](https://github.com/mikepadiernos/plasma-impresario/issues/382) |
| Keep an account's previous OAuth grant until Account Settings is saved                                            | [#428](https://github.com/mikepadiernos/plasma-impresario/issues/428) |
| Skip revocation when signing out in Account Settings if another account shares the OAuth grant                    | [#429](https://github.com/mikepadiernos/plasma-impresario/issues/429) |

## Related caveats and issues

A dash marks a caveat without its own issue.

| Caveat                                                                                         | Issue                                                                 | Board               |
| ---------------------------------------------------------------------------------------------- | --------------------------------------------------------------------- | ------------------- |
| [Multiple accounts](../CAVEATS.md#multiple-accounts)                                           | [#262](https://github.com/mikepadiernos/plasma-impresario/issues/262) | ![Merged][merged]   |
| [OAuth sign-in](../CAVEATS.md#oauth-sign-in)                                                   | [#362](https://github.com/mikepadiernos/plasma-impresario/issues/362) | ![Review][review]   |
| [Server settings discovery](../CAVEATS.md#server-settings-discovery)                           | [#466](https://github.com/mikepadiernos/plasma-impresario/issues/466) | ![Backlog][backlog] |
| [Provider setup and Gmail](../CAVEATS.md#provider-setup-and-gmail)                             | [#473](https://github.com/mikepadiernos/plasma-impresario/issues/473) | ![Backlog][backlog] |
| [POP3 accounts](../CAVEATS.md#pop3-accounts)                                                   | [#478](https://github.com/mikepadiernos/plasma-impresario/issues/478) | ![Backlog][backlog] |
| [JMAP accounts](../CAVEATS.md#jmap-accounts)                                                   | [#488](https://github.com/mikepadiernos/plasma-impresario/issues/488) | ![Backlog][backlog] |
| [Background header loading](../CAVEATS.md#background-header-loading)                           | —                                                                     | —                   |
| [System sleep and account notifications](../CAVEATS.md#system-sleep-and-account-notifications) | [#476](https://github.com/mikepadiernos/plasma-impresario/issues/476) | ![Backlog][backlog] |

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[defined]: https://img.shields.io/badge/Defined-57606a
[merged]: https://img.shields.io/badge/Merged-8250df
[review]: https://img.shields.io/badge/Review-2f81f7
