# Mail UI reference

**[Documentation](../README.md)** · **[Roadmap](../ROADMAP.md)** ·
**[Caveats](../CAVEATS.md)** ·
**[Interface design](../philosophy/designs.md)** ·
**[Backend parity](backend.md)**

This page records the UI reference patterns Plasma Impresario aims for and
checks the current mail interface against them. Trojitá is the primary reference
for layout and interaction; Kontact is a secondary reference for KDE integration
and polish. Statuses were re-verified against `src/Gui/` on 2026-11-29.

> [!IMPORTANT]
>
> The parity sections are **reference targets, not current behavior**. Only the
> [current baseline](#current-baseline) describes what the code does today. The
> [interface design](../philosophy/designs.md#current-interface) is the source
> of truth for the current interface; the [roadmap](../ROADMAP.md) is the source
> of truth for planned work.

| Badge                                     | Meaning                                                                                                                                               |
| ----------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------- |
| ![Exists][exists]                         | In `main` and covered by offscreen or synthetic-server tests                                                                                          |
| ![Needs verification][needs-verification] | Exists, but depends on Plasma desktop behavior that only the [M14](../ROADMAP.md#m14-real-plasma-session-verification) real-session check can confirm |
| ![Planned][planned]                       | A roadmap target that is not implemented yet                                                                                                          |

## Contents

- [Current baseline](#current-baseline)
- [Reference hierarchy](#reference-hierarchy)
- [Interaction goals](#interaction-goals)
- [Layout expectations](#layout-expectations)
- [Accessibility and polish](#accessibility-and-polish)
- [Parity checklist](#parity-checklist)

## Current baseline

The Qt Widgets interface inherited from Trojitá sits in a shell with left, main
and right columns and a footer. With default settings it keeps the classic
three-pane look: the Navigation toolbar docks at the left window edge and the
menu bar is hidden. The
[current interface](../philosophy/designs.md#current-interface) section of the
design guide describes the layouts, embedded panels, saved sizes and settings
keys; this page does not repeat them.

> [!NOTE]
>
> M01–M12 are merged into `main`. Offscreen tests and opt-in live tests against
> a disposable synthetic Dovecot (`tools/dev-container/`) cover the interface; a
> real Plasma session has not been checked yet. M14
> ([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319)) tracks
> that check.

The main window is `MainWindow` in `src/Gui/Window.cpp`, and the folder sidebar
is `AccountSidebar`. The embedded panels are in `src/Gui/`: `AttachmentPanel`,
`MessageDetailsPanel`, `ContactPanel`, `RelatedMessagesPanel`,
`SearchResultsPanel` and `AgendaPanel` (My Day).

| Area               | Status            | Current behavior                                                                                                                                                                                 | Tracking                                                                                                                                                                                                                      |
| ------------------ | ----------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Shell regions      | ![Exists][exists] | Optional header, left, main and right columns, and a footer; side columns and the footer appear only while they hold content                                                                     | M02 [#35](https://github.com/mikepadiernos/plasma-impresario/issues/35), [#74](https://github.com/mikepadiernos/plasma-impresario/issues/74)                                                                                  |
| Sidebar and layout | ![Exists][exists] | Mailbox tree in either side column; message list and reader stacked (Compact), side by side (Wide) or one panel at a time; region sizes saved per layout                                         | M02 [#35](https://github.com/mikepadiernos/plasma-impresario/issues/35)                                                                                                                                                       |
| Embedded panels    | ![Exists][exists] | Six panels: Attachments (on by default), Message Details, Contacts, Related Messages, Search Results and My Day (off by default), each with Show, Hide When Empty and a placement                | M02 [#35](https://github.com/mikepadiernos/plasma-impresario/issues/35), M05 [#348](https://github.com/mikepadiernos/plasma-impresario/issues/348), M06 [#304](https://github.com/mikepadiernos/plasma-impresario/issues/304) |
| Focus cycling      | ![Exists][exists] | <kbd>F6</kbd> and <kbd>Shift</kbd>+<kbd>F6</kbd> move through the header, folder sidebar, quick search, message list, reader and shown panels in screen order, mirrored in right-to-left layouts | M02 [#80](https://github.com/mikepadiernos/plasma-impresario/issues/80), [#349](https://github.com/mikepadiernos/plasma-impresario/issues/349)                                                                                |
| Multiple accounts  | ![Exists][exists] | One window holds several accounts; the sidebar's **Unified Inbox** row and account headers switch between them, and the toolbar has no account selector (commit `44d78c4a`)                      | [#222](https://github.com/mikepadiernos/plasma-impresario/issues/222)                                                                                                                                                         |
| Account grouping   | ![Exists][exists] | With two or more accounts, the sidebar shows a header per account with its status and unread count; the active account's folders expand below it                                                 | M02 [#80](https://github.com/mikepadiernos/plasma-impresario/issues/80)                                                                                                                                                       |
| Unified inbox      | ![Exists][exists] | Combines selected accounts' inboxes while keeping each message's source account and folder, also when replying; threading and Group By work in it                                                | M03 [#223](https://github.com/mikepadiernos/plasma-impresario/issues/223), [#532](https://github.com/mikepadiernos/plasma-impresario/issues/532) ([PR #535](https://github.com/mikepadiernos/plasma-impresario/pull/535))     |
| Message rows       | ![Exists][exists] | Two-line, card and column rows; Compact and Comfortable density in **View › Row Density**                                                                                                        | [#75](https://github.com/mikepadiernos/plasma-impresario/issues/75), [#87](https://github.com/mikepadiernos/plasma-impresario/issues/87), [#285](https://github.com/mikepadiernos/plasma-impresario/issues/285)               |
| Message security   | ![Exists][exists] | The Message Details panel shows the reader's signature verification and decryption results                                                                                                       | M04 [#303](https://github.com/mikepadiernos/plasma-impresario/issues/303)                                                                                                                                                     |
| Search             | ![Exists][exists] | Search across folders and accounts, saved searches as virtual folders, a search builder, an opt-in local index and related messages from the server                                              | M05 [#324](https://github.com/mikepadiernos/plasma-impresario/issues/324), [#302](https://github.com/mikepadiernos/plasma-impresario/issues/302)                                                                              |
| Session restore    | ![Exists][exists] | Layout, density and the selected folder and message are restored; UIDVALIDITY is checked before selecting a saved message                                                                        | [#81](https://github.com/mikepadiernos/plasma-impresario/issues/81)                                                                                                                                                           |
| Status bar         | ![Exists][exists] | Connection and authentication state, background-account alerts, **Activity**, **Outbox** and **Sign In…** buttons                                                                                | [#79](https://github.com/mikepadiernos/plasma-impresario/issues/79), [#113](https://github.com/mikepadiernos/plasma-impresario/issues/113), [#378](https://github.com/mikepadiernos/plasma-impresario/issues/378)             |
| Notifications      | ![Exists][exists] | One updatable new-mail notification per account; background-account errors raise a desktop notification                                                                                          | M07 [#377](https://github.com/mikepadiernos/plasma-impresario/issues/377)                                                                                                                                                     |
| Tabs and settings  | ![Exists][exists] | Optional mail workspace tabs, grouped settings, Compact, Comfortable and Focus presets, and an optional Vim mode                                                                                 | M08 [#246](https://github.com/mikepadiernos/plasma-impresario/issues/246), [#114](https://github.com/mikepadiernos/plasma-impresario/issues/114), [#437](https://github.com/mikepadiernos/plasma-impresario/issues/437)       |
| App-local themes   | ![Exists][exists] | Follows Plasma's palette, accent and icon theme by default; opt-in schemes, accent, tints, effects, fonts, spacing and theme profiles                                                            | M09 [#10](https://github.com/mikepadiernos/plasma-impresario/issues/10) ([PR #504](https://github.com/mikepadiernos/plasma-impresario/pull/504))                                                                              |
| Tray icon          | ![Exists][exists] | Optional tray icon with the current account's unread count and offline state; network errors appear as tray messages while the window is inactive                                                | Inherited from Trojitá                                                                                                                                                                                                        |
| Diagnostics        | ![Exists][exists] | Debug docks: Everything, IMAP Tasks, MIME Tree and Protocol log                                                                                                                                  | Inherited from Trojitá                                                                                                                                                                                                        |

The interface does not yet provide the following:

| Area                                               | Status              | Tracking                                                                                                                                                                                |
| -------------------------------------------------- | ------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Designed header with search, compose and status    | ![Planned][planned] | [M13.02](../ROADMAP.md#m13-refinements) [#306](https://github.com/mikepadiernos/plasma-impresario/issues/306)                                                                           |
| Sliding and floating panels; rearranging panels    | ![Planned][planned] | [M13.02](../ROADMAP.md#m13-refinements) [#307](https://github.com/mikepadiernos/plasma-impresario/issues/307)                                                                           |
| Toolbar customization and navigation icon toolbar  | ![Planned][planned] | [M13.02](../ROADMAP.md#m13-refinements) [#151](https://github.com/mikepadiernos/plasma-impresario/issues/151)                                                                           |
| Per-account sync progress and last successful sync | ![Planned][planned] | [M13.03](../ROADMAP.md#m13-refinements) [#160](https://github.com/mikepadiernos/plasma-impresario/issues/160)                                                                           |
| Outlook, Microsoft 365 and Exchange accounts       | ![Planned][planned] | [M15](../ROADMAP.md#m15-microsoft-accounts-and-exchange) [#388](https://github.com/mikepadiernos/plasma-impresario/issues/388), blocked; see [TODO](../TODO.md#m15-microsoft-milestone) |

See [caveats and security](../CAVEATS.md) for limitations of the features that
exist.

## Reference hierarchy

### Primary: Trojitá

Trojitá is the baseline for the core mail UI because it is a Qt/KDE IMAP client
focused on correctness, clarity and lightweight desktop use.

Parity targets:

- Account and folder navigation is compact, predictable and visually subordinate
  to the message area.
- The message list and reading pane feel like a focused work surface rather than
  a heavy dashboard.
- The layout keeps a clear split between the folder and account hierarchy, the
  message list and the reader.
- The interface favors readability, low visual noise and efficient
  keyboard-first use.
- Toolbar actions are limited to the most important mailbox operations and are
  easy to scan.

### Secondary: Kontact suite

Kontact is the KDE-native reference for desktop cohesion, integration patterns
and system-level polish.

Parity targets:

- The app feels at home in KDE and Plasma, with consistent spacing, iconography
  and interaction patterns.
- Mail fits the broader desktop workflow and the conventions of the Kontact
  suite.
- Status, notifications and account state read as part of a coherent KDE
  application ecosystem rather than as standalone app behavior.
- The visual language stays modern and desktop-native without copying the exact
  KMail layout.

## Interaction goals

- Define a clear reading workflow: account and folder selection, message list,
  reader and context actions.
- Keep the primary mail work surface readable and uncluttered, even with dense
  folders.
- Favor compact density and efficient navigation over decorative chrome.
- Treat keyboard navigation and accessible focus states as first-class
  behaviors.
- Keep message operations clearly distinct from account-level management.

## Layout expectations

- Folder and account navigation stays visually distinct and easy to scan.
- Message list rows communicate status, unread state and thread context without
  overloading the UI.
- The reader keeps a calm, document-like reading experience with strong
  typography and contrast.
- Search and filter controls are easy to discover without dominating screen
  space.
- Compact actions such as reply, forward, archive and mark read stay close to
  the message context.

## Accessibility and polish

- Respect KDE accessibility and contrast conventions.
- Keep focus order obvious and predictable for keyboard users.
- Use clear unread and read states and action affordances.
- Keep status feedback visible without becoming intrusive.
- Keep light and dark theme behavior consistent across the app shell and message
  content.

## Parity checklist

| Area                                  | Status                                    | Current state                                                                                                                                                                                                                                                                 |
| ------------------------------------- | ----------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Message list and reader behavior      | ![Exists][exists]                         | Reworked in [M03](../ROADMAP.md#m03-mail-operations-sorting-and-folder-management) and [M04](../ROADMAP.md#m04-reading-and-conversation-flow), with card rows from [M09](../ROADMAP.md#m09-themes-and-branding-foundation)                                                    |
| Folder and account layout             | ![Exists][exists]                         | Sidebar placement, the **Unified Inbox** row and per-account headers that switch accounts; the designed header is ![Planned][planned] in [M13.02](../ROADMAP.md#m13-refinements) ([#306](https://github.com/mikepadiernos/plasma-impresario/issues/306))                      |
| Search and filter UI                  | ![Exists][exists]                         | Quick filters, cross-account search, saved searches as virtual folders, a search builder and the Search Results panel from [M05](../ROADMAP.md#m05-search-and-indexing) ([#324](https://github.com/mikepadiernos/plasma-impresario/issues/324))                               |
| Notifications and status feedback     | ![Needs verification][needs-verification] | Status-bar connection state, **Activity** and per-account new-mail notifications exist ([#377](https://github.com/mikepadiernos/plasma-impresario/issues/377)); Plasma notification behavior is checked in [M14](../ROADMAP.md#m14-real-plasma-session-verification)          |
| Theme and contrast support            | ![Needs verification][needs-verification] | Follows Plasma's palette, accent and icon theme by default; [M09](../ROADMAP.md#m09-themes-and-branding-foundation) adds opt-in app-local themes, tested offscreen at 200% scale. Checks in a Plasma session are in [M14](../ROADMAP.md#m14-real-plasma-session-verification) |
| Keyboard navigation and focus clarity | ![Needs verification][needs-verification] | <kbd>F6</kbd> region cycling and keyboard triage ([#92](https://github.com/mikepadiernos/plasma-impresario/issues/92)) exist and AT-SPI scenarios cover them ([#380](https://github.com/mikepadiernos/plasma-impresario/issues/380)); not yet checked in Plasma               |
| Toolbar customization                 | ![Planned][planned]                       | [M13.02](../ROADMAP.md#m13-refinements) ([#151](https://github.com/mikepadiernos/plasma-impresario/issues/151))                                                                                                                                                               |
| KDE and Plasma integration            | ![Needs verification][needs-verification] | [M06](../ROADMAP.md#m06-desktop-integration-and-provider-support) desktop integration is merged; see the [KDE Plasma integration guide](../integrations/kde-plasma.md). The real-session check is [M14](../ROADMAP.md#m14-real-plasma-session-verification)                   |

[exists]: https://img.shields.io/badge/Exists-1a7f37
[needs-verification]: https://img.shields.io/badge/Needs_verification-0969da
[planned]: https://img.shields.io/badge/Planned-6e7781
