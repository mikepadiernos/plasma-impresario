# Inspiration gap review

**[Documentation hub](../README.md)** · **[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Cross-product quality](../refinements/00-cross-product-quality.md)** ·
**[Inspirations](../philosophy/inspirations.md)** · **[Scope](../philosophy/scope.md)** ·
**[Workflow friction](workflow-friction.md)** · **[Pending tasks](../TODO.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

This page compares the workflows Plasma Impresario supports with the
principles each [inspiration](../philosophy/inspirations.md) contributes, and
ranks the gaps that remain
([#142](https://github.com/mikepadiernos/plasma-impresario/issues/142)). It is
the counterpart of the [workflow friction review](workflow-friction.md): that
page asks how well the existing workflows work, this one asks which adopted
principles they do not yet meet. Recorded on 2026-12-01 on
`feature/m13-refinements`.

![Issue #142: Completed](https://img.shields.io/badge/%23142-Completed-1a7f37)
![Principles: 43](https://img.shields.io/badge/Principles-43-2f81f7)
![Met: 29](https://img.shields.io/badge/Met-29-1a7f37)
![Partial: 6](https://img.shields.io/badge/Partial-6-bf8700)
![Planned: 5](https://img.shields.io/badge/Planned-5-6e7781)
![Gap: 3](https://img.shields.io/badge/Gap-3-cf222e)

Legend: ![Met][met] the supported workflow follows the principle ·
![Partial][partial] part of it is followed · ![Planned][planned] an open
roadmap item covers it · ![Gap][gap] neither the code nor the roadmap covers it

> [!IMPORTANT]
>
> The inspirations are references, not feature lists. A principle counts as
> met when the workflow serves the same purpose in a Plasma-native way, not
> when it copies the other product. A gap is ranked by its effect on mail
> work in Plasma Impresario, never only because another client has the
> feature, and a gap is not a commitment to close it.

## Contents

- [Method](#method)
- [Principles by reference](#principles-by-reference)
- [Prioritized gaps](#prioritized-gaps)
- [Not pursued](#not-pursued)
- [What was checked](#what-was-checked)

## Method

Each bullet of a reference in [inspirations](../philosophy/inspirations.md)
is one principle; the E-Mail principles are taken from its
[adoptable patterns](../philosophy/inspirations.md#adoptable-e-mail-patterns),
and the Qt implementation examples, which contribute techniques rather than
workflows, are left out. Every status was checked against the code on this
branch, the [workflow inventory](workflow-inventory.md) and the open
[M13 items](../ROADMAP.md#m13-refinements), with plain Qt in the development
container. How the workflows look and behave in a real Plasma session waits
for [M14](../ROADMAP.md#m14-real-plasma-session-verification).

Priorities use the same scale as the friction review: ![P1][p1] blocks a
frequent task or makes a mistake hard to take back, ![P2][p2] slows a frequent
task, ![P3][p3] concerns discoverability or a less frequent task.

## Principles by reference

### Foundational

| Reference   | Principle                                               | Status              | Evidence or next step                                                                                                                                                                                                                                                                                                                         |
| ----------- | ------------------------------------------------------- | ------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Trojitá     | Local-first, desktop-native mail interaction            | ![Met][met]         | The inherited IMAP model, the offline cache and the outbox                                                                                                                                                                                                                                                                                    |
| Trojitá     | Account and folder navigation separate from reading     | ![Met][met]         | The five-region shell of M02 keeps the folder sidebar, message list and reader apart                                                                                                                                                                                                                                                          |
| Trojitá     | IMAP correctness and protocol cleanliness               | ![Met][met]         | Parser and task tests; live Dovecot checks in the [operations coverage](operations-coverage.md)                                                                                                                                                                                                                                               |
| Trojitá     | A lightweight KDE-style client                          | ![Met][met]         | Startup and memory are tracked in [performance](performance.md)                                                                                                                                                                                                                                                                               |
| Plasma Opus | Five regions, configurable panels and toolbar placement | ![Partial][partial] | Regions and embedded panels exist; toolbar placement anywhere, the header toolbar and floating panels are [#151](https://github.com/mikepadiernos/plasma-impresario/issues/151), [#306](https://github.com/mikepadiernos/plasma-impresario/issues/306) and [#307](https://github.com/mikepadiernos/plasma-impresario/issues/307)              |
| Plasma Opus | Shared theme profiles, query syntax and Vim mode        | ![Partial][partial] | Theme profiles, query syntax and Vim mode settings are shared; spacing scale, corner markers and accordion headers are [#487](https://github.com/mikepadiernos/plasma-impresario/issues/487), [#486](https://github.com/mikepadiernos/plasma-impresario/issues/486) and [#562](https://github.com/mikepadiernos/plasma-impresario/issues/562) |
| Plasma Opus | Useful without the companion app                        | ![Met][met]         | Every Plasma Opus handoff falls back when the app is missing; see [integration validation](integration-validation.md)                                                                                                                                                                                                                         |
| Kontact     | Fit with KDE and Plasma conventions                     | ![Met][met]         | KConfig, KNotifications, KIO and the Plasma icon theme; checked in a Plasma session in M14                                                                                                                                                                                                                                                    |
| Kontact     | Integration-minded interaction modes                    | ![Met][met]         | **Add to Calendar…**, **Save as Note** and contact lookup, through Akonadi when it is available                                                                                                                                                                                                                                               |
| Kontact     | Clean treatment of personal-information tasks           | ![Met][met]         | The **My Day** panel lists today's events, open tasks and messages to follow up                                                                                                                                                                                                                                                               |
| Kontact     | KDE account and system integration                      | ![Met][met]         | QtKeychain with KWallet for passwords, and KDE Online Accounts for Nextcloud                                                                                                                                                                                                                                                                  |

### Selective

| Reference    | Principle                                                     | Status              | Evidence or next step                                                                                                                                                                                                           |
| ------------ | ------------------------------------------------------------- | ------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Aqua Mail    | Readable density and multi-line summaries                     | ![Met][met]         | Compact, comfortable and multi-line rows from M03; narrow windows and scales are [#153](https://github.com/mikepadiernos/plasma-impresario/issues/153)                                                                          |
| Aqua Mail    | Quick actions in the message list                             | ![Partial][partial] | Hovering a multi-line row toggles read and flag; archive, move and delete are keys and menus only. See [gap 4](#prioritized-gaps)                                                                                               |
| Aqua Mail    | Compact triage with fast search and filters                   | ![Met][met]         | Quick filters and local-first search from M05                                                                                                                                                                                   |
| Aqua Mail    | Conversations visible with little clutter                     | ![Met][met]         | Threading with the subject fallback of M04                                                                                                                                                                                      |
| Aqua Mail    | Account grouping with actions close to the list               | ![Met][met]         | The unified inbox and account groups from M03                                                                                                                                                                                   |
| Aqua Mail    | Per-account and per-folder notification settings              | ![Met][met]         | `UiUtils::NewMail` announces the INBOX by default and other folders when turned on, per account; refined in [#191](https://github.com/mikepadiernos/plasma-impresario/issues/191)                                               |
| Aqua Mail    | Attachments and content loaded on demand                      | ![Met][met]         | Body parts are fetched when shown; the attachments panel reads a part only when it is opened                                                                                                                                    |
| Vivaldi Mail | Unified access to IMAP and POP3 accounts                      | ![Met][met]         | POP3 retrieval since M06.05, and JMAP                                                                                                                                                                                           |
| Vivaldi Mail | Indexed mail and saved searches, including offline            | ![Met][met]         | The opt-in full-text index and saved searches as folders, M05                                                                                                                                                                   |
| Vivaldi Mail | Distinct unseen and unread indicators                         | ![Gap][gap]         | The list shows unread only; new mail is told apart in notifications, not in the list. See [gap 5](#prioritized-gaps)                                                                                                            |
| Vivaldi Mail | Several views of a message without moving it                  | ![Met][met]         | Saved searches, mailing-list views, tabs and **Open message in New Window…**                                                                                                                                                    |
| Vivaldi Mail | Keyboard shortcuts and navigation history                     | ![Partial][partial] | Single-key triage and configurable shortcuts exist; there is no history of viewed messages or folders. See [gap 6](#prioritized-gaps)                                                                                           |
| Vivaldi Mail | Queued outgoing messages                                      | ![Met][met]         | The persistent outbox of M10 never sends twice                                                                                                                                                                                  |
| Thunderbird  | Switch between open views without losing context              | ![Met][met]         | Optional tabs from M08 keep each tab's folder and open message across restarts                                                                                                                                                  |
| Thunderbird  | Unobtrusive tab bar                                           | ![Met][met]         | Tabs are off by default, a project decision                                                                                                                                                                                     |
| eM Client    | Communication and attachment history for a contact            | ![Partial][partial] | The contact and related-messages panels list the sender's messages; their attachments are not gathered in one place. See [gap 7](#prioritized-gaps)                                                                             |
| eM Client    | Command palette, pinning, snoozing and reply reminders        | ![Gap][gap]         | None exists; flagged and `$TODO` messages in **My Day** are the only follow-up list. See [gap 8](#prioritized-gaps)                                                                                                             |
| eM Client    | Templates and reusable text                                   | ![Gap][gap]         | None exists beyond signatures. See [gap 9](#prioritized-gaps)                                                                                                                                                                   |
| eM Client    | Recoverable, account-aware spam controls                      | ![Planned][planned] | **Mark as Junk** and **Mark as Not Junk** set IMAP keywords; the design is [#185](https://github.com/mikepadiernos/plasma-impresario/issues/185)                                                                                |
| The Bat!     | Dense, keyboard-first processing                              | ![Met][met]         | Single keys for next unread, archive, move, flag and junk; the optional Vim mode from M08                                                                                                                                       |
| The Bat!     | Folder organization for large volumes                         | ![Met][met]         | Folder management from M03                                                                                                                                                                                                      |
| The Bat!     | Rule-based filtering, sorting and triage                      | ![Partial][partial] | Rules from M07, including rules made from searches; inspecting rule order and testing matches first is [#179](https://github.com/mikepadiernos/plasma-impresario/issues/179)                                                    |
| The Bat!     | Bulk actions and batching                                     | ![Planned][planned] | Bulk operations exist; per-message results and cancellation versus rollback are [#166](https://github.com/mikepadiernos/plasma-impresario/issues/166) and [#169](https://github.com/mikepadiernos/plasma-impresario/issues/169) |
| The Bat!     | Thread-aware behavior in dense folders                        | ![Met][met]         | Threaded lists and **Select All with This Subject**                                                                                                                                                                             |
| ePim         | Organized structures and local storage                        | ![Met][met]         | The offline cache and the POP3 store                                                                                                                                                                                            |
| ePim         | Tags, grouping and personal organization                      | ![Planned][planned] | Nine favorite tags as IMAP keywords, with keys <kbd>1</kbd> to <kbd>9</kbd>; how tags work with folders, search and rules is [#180](https://github.com/mikepadiernos/plasma-impresario/issues/180)                              |
| ePim         | Categorization beyond folders                                 | ![Met][met]         | Tags, saved searches and mailing-list views                                                                                                                                                                                     |
| ePim         | A desktop mindset that complements Plasma                     | ![Met][met]         | Workspaces from M08 and the **My Day** panel from M06.04                                                                                                                                                                        |
| E-Mail       | Server settings discovered, then a real sign-in before saving | ![Planned][planned] | Discovery is done in M06.05; the sign-in check is [#382](https://github.com/mikepadiernos/plasma-impresario/issues/382)                                                                                                         |
| E-Mail       | Recent mail first and an outbox that never sends twice        | ![Met][met]         | M10                                                                                                                                                                                                                             |
| E-Mail       | Header, link and local-file hardening                         | ![Met][met]         | M06.06, with hostile-mail tests                                                                                                                                                                                                 |
| E-Mail       | Quiet notifications and short undo for moves and deletions    | ![Planned][planned] | Notifications are done; **Undo Move** needs the server's COPYUID until moves are delayed, [#383](https://github.com/mikepadiernos/plasma-impresario/issues/383)                                                                 |

## Prioritized gaps

Gaps and partial principles, highest priority first. Items with an open roadmap
issue keep it; the others have no roadmap item and are candidates only.

| #   | Priority  | Gap                                                                                                                 | Reference    | Next step                                                                                                                                                                                                                                                                                  |
| --- | --------- | ------------------------------------------------------------------------------------------------------------------- | ------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| 1   | ![P2][p2] | Undo of a move or deletion depends on the server reporting COPYUID                                                  | E-Mail       | Delay moves locally, [#383](https://github.com/mikepadiernos/plasma-impresario/issues/383)                                                                                                                                                                                                 |
| 2   | ![P2][p2] | A mistyped password or server is found only after the account is saved                                              | E-Mail       | Sign in before saving, [#382](https://github.com/mikepadiernos/plasma-impresario/issues/382)                                                                                                                                                                                               |
| 3   | ![P2][p2] | Rules with destructive actions cannot be tested before they run, and batch results do not say which messages failed | The Bat!     | [#179](https://github.com/mikepadiernos/plasma-impresario/issues/179), [#166](https://github.com/mikepadiernos/plasma-impresario/issues/166), [#169](https://github.com/mikepadiernos/plasma-impresario/issues/169)                                                                        |
| 4   | ![P3][p3] | Archive, move and delete have no pointer target on the row; the keyboard and menus cover them                       | Aqua Mail    | Consider row actions with the consistent quick actions of [#165](https://github.com/mikepadiernos/plasma-impresario/issues/165); keep the row readable at compact density                                                                                                                  |
| 5   | ![P3][p3] | Mail that arrived since the folder was last viewed looks like any other unread mail                                 | Vivaldi Mail | Consider a separate new-mail mark among the dense indicators of [#167](https://github.com/mikepadiernos/plasma-impresario/issues/167); IMAP `\Recent` is unreliable, so it would follow the notification rules of `UiUtils::NewMail`                                                       |
| 6   | ![P3][p3] | No back and forward through viewed messages and folders, apart from **Navigate Back** in the One At a Time layout   | Vivaldi Mail | Consider a history with the **Go** menu planned in the [app menu specification](../refinements/menus/app-menu.md), [#149](https://github.com/mikepadiernos/plasma-impresario/issues/149)                                                                                                   |
| 7   | ![P3][p3] | The attachments of a contact's messages are not gathered in one place                                               | eM Client    | Candidate; a `has:attachment` search for the sender already finds them                                                                                                                                                                                                                     |
| 8   | ![P3][p3] | No command palette, pinning, snoozing or reply reminders                                                            | eM Client    | Candidates; a palette could use KDE's `KCommandBar` from KConfigWidgets, which is not a dependency yet. Snoozing and reminders need persistence and account scope defined first, as the [design](../philosophy/designs.md#em-client-inspired-feature-candidates) says                      |
| 9   | ![P3][p3] | No templates or reusable text                                                                                       | eM Client    | Candidate for the composer; drafts and signatures are the current workaround                                                                                                                                                                                                               |
| 10  | ![P3][p3] | Toolbar placement, spacing and section headers do not yet match Plasma Opus                                         | Plasma Opus  | [#151](https://github.com/mikepadiernos/plasma-impresario/issues/151), [#486](https://github.com/mikepadiernos/plasma-impresario/issues/486), [#487](https://github.com/mikepadiernos/plasma-impresario/issues/487), [#562](https://github.com/mikepadiernos/plasma-impresario/issues/562) |

No gap is ranked ![P1][p1]: every frequent task the inspirations describe can
be done and taken back, even where a step is slower than it should be.

## Not pursued

These inspiration features are deliberately left out, as the
[scope](../philosophy/scope.md) and [inspirations](../philosophy/inspirations.md)
pages decide:

- Mobile gestures such as swipes from Aqua Mail; the desktop equivalent is the
  keyboard and context menus.
- The Bat!'s full classic layout; its density and rules are adopted instead.
- Cross-device sync of pins, snoozes and reminders, which would need a
  provider service that IMAP does not offer.
- Code from E-Mail, which is GPL-3.0-or-later; only its ideas are adopted.

## What was checked

| Check                                                                            | What it shows                                                                   |
| -------------------------------------------------------------------------------- | ------------------------------------------------------------------------------- |
| `src/Gui/MsgListView.cpp`, `src/Gui/MsgItemDelegate.cpp`                         | Row density, hover toggles for read and flag, the unread mark                   |
| `src/UiUtils/NewMail.h`                                                          | Per-account and per-folder announcement of new mail                             |
| `src/Gui/ContactPanel.h`, `src/Gui/RelatedMessagesPanel.h`                       | Contact and conversation history in the reader's panels                         |
| `src/UiUtils/Agenda.h`                                                           | Follow-up messages in **My Day** are the flagged and `$TODO` ones               |
| `src/Gui/Window.cpp`                                                             | Tag keys, selection actions and the absence of history and palette actions      |
| `src/UiUtils/MailTabs.h`, `src/UiUtils/SavedSearches.h`, `src/Composer/Outbox.h` | Tabs, saved searches and the outbox                                             |
| [Workflow inventory](workflow-inventory.md)                                      | Entry points of every workflow named above, and the tests that cover them       |
| `test_WorkflowInventory`, `test_AcceptanceMap`                                   | The inventory and acceptance map still match the menus and tests on this branch |

[p1]: https://img.shields.io/badge/P1-cf222e
[p2]: https://img.shields.io/badge/P2-bf8700
[p3]: https://img.shields.io/badge/P3-6e7781
[met]: https://img.shields.io/badge/Met-1a7f37
[partial]: https://img.shields.io/badge/Partial-bf8700
[planned]: https://img.shields.io/badge/Planned-6e7781
[gap]: https://img.shields.io/badge/Gap-cf222e
