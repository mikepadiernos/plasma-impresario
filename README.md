# Plasma Impresario

<p align="center">
  <img src="src/icons/plasma-impresario.svg" width="200" height="200"
    alt="Plasma Impresario envelope and golden spiral icon">
</p>

<p align="center">
  <strong>A focused IMAP mail client for the KDE Plasma desktop</strong><br>
  Forked from Trojitá · C++20 · Qt 6 · KDE Frameworks 6
</p>

<p align="center">
  <img alt="KDE Plasma only" src="https://img.shields.io/badge/KDE_Plasma-only-1d99f3?logo=kde&logoColor=white">
  <img alt="Qt 6.7 or later" src="https://img.shields.io/badge/Qt-6.7%2B-41cd52?logo=qt&logoColor=white">
  <img alt="KDE Frameworks 6.26 or later" src="https://img.shields.io/badge/KF6-6.26%2B-1d99f3?logo=kde&logoColor=white">
  <img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-00599c?logo=cplusplus&logoColor=white">
  <img alt="Licensed under GPL v2 or v3" src="https://img.shields.io/badge/license-GPL_v2%20%7C%20v3-blue">
  <img alt="Status: in development" src="https://img.shields.io/badge/status-in_development-orange">
</p>

**[Documentation hub](docs/README.md)** · **[Screenshots](#screenshots)** ·
**[Status](#project-status)** · **[Features](#implemented-today)** ·
**[Build and run](#build-and-run)** · **[Roadmap](docs/ROADMAP.md)** ·
**[Security](SECURITY.md)** · **[Caveats](docs/CAVEATS.md)**

Plasma Impresario turns the Trojitá IMAP client into a Plasma-native mail
application for focused reading, account management and desktop integration.
It runs on KDE Plasma only; other desktop environments are outside its scope.

This page is the front door: what works today, how far each milestone has
got and how to build the app. The [roadmap](docs/ROADMAP.md) owns the plan,
the [caveats](docs/CAVEATS.md) own the limitations and the
[documentation hub](docs/README.md) lists every other guide.

> [!IMPORTANT]
>
> Plasma Impresario is in development. Milestones M01–M12 are merged into
> `main` and verified with offscreen tests and disposable mail and Nextcloud
> servers. Nothing has been checked in a real Plasma session yet
> ([M14](docs/ROADMAP.md#m14-real-plasma-session-verification)), and the
> release is [not ready](docs/RELEASE.md#release-decision).

**Legend:** ![Verified][verified] checked against a disposable Dovecot,
Stalwart or Nextcloud server · ![Offscreen tests][offscreen] covered by
automated tests without a live server · ![Needs verification][needs-verification]
not yet checked end to end · board status: ![Backlog][backlog]
![Defined][defined] ![Merged][merged]

## Contents

- [Screenshots](#screenshots)
- [Project status](#project-status)
- [Implemented today](#implemented-today)
  - [Trojitá foundation](#trojitá-foundation)
  - [Accounts and providers](#accounts-and-providers)
  - [Shell and navigation](#shell-and-navigation)
  - [Mail operations and triage](#mail-operations-and-triage)
  - [Reading and conversations](#reading-and-conversations)
  - [Composing and sending](#composing-and-sending)
  - [Searching and saved searches](#searching-and-saved-searches)
  - [Rules, notifications and activity](#rules-notifications-and-activity)
  - [Desktop integration](#desktop-integration)
  - [Settings, themes and accessibility](#settings-themes-and-accessibility)
  - [Nextcloud](#nextcloud)
  - [Reliability and release quality](#reliability-and-release-quality)
- [Command line](#command-line)
- [Build and run](#build-and-run)
- [Product direction](#product-direction)
- [Documentation](#documentation)
- [Application icon](#application-icon)
- [License](#license)

## Screenshots

Captured by `test_LiveImapPanels` against a synthetic mailbox in the headless
[dev container](CONTRIBUTING.md#live-mail-screenshots-and-a-vnc-view), so they
show the container's default Qt style rather than a Plasma theme.

<p align="center">
  <img src="docs/screenshots/mail-shell-compact.png" width="900"
    alt="Compact layout: folder tree on the left, message list stacked above
    the reader, and the Attachments panel below the reader">
  <br>
  <em>Compact layout with the Attachments panel below the reader</em>
</p>

<details>
<summary>More layouts</summary>

<p align="center">
  <img src="docs/screenshots/mail-shell-wide-side-panels.png" width="900"
    alt="Wide layout: message list beside the reader, with Message Details,
    Contacts and Related Messages panels in the right column">
  <br>
  <em>Wide layout with Message Details, Contacts and Related Messages
  in the right column</em>
</p>

<p align="center">
  <img src="docs/screenshots/mail-shell-panels-around-reader.png" width="900"
    alt="Panels around the reader: Message Details in the left column,
    Contacts in the right column, Attachments and Related Messages in the
    footer">
  <br>
  <em>Panels around the reader: details on the left, contacts on the right,
  attachments and related messages in the footer</em>
</p>

</details>

## Project status

As of 2026-11-29. **Done** counts roadmap features whose issues are
![Completed][completed] or ![Merged][merged] on the
[project board](https://github.com/users/mikepadiernos/projects/4); **Board**
is the status of the milestone's parent issue.

| Milestone                                                                                    | Done                                                                 | Board                       | Notes                                                                                                                                                                                                                                                                                                                                       |
| -------------------------------------------------------------------------------------------- | -------------------------------------------------------------------- | --------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [M01](docs/ROADMAP.md#m01-kde--qt6-compatibility-baseline) KDE / Qt 6 baseline               | ![19 of 19 done](https://img.shields.io/badge/19%2F19-100%25-1a7f37) | ![Merged][merged]           | Builds, installs and launches with Qt 6 and KF6                                                                                                                                                                                                                                                                                             |
| [M02](docs/ROADMAP.md#m02-shell-accounts-and-core-mailbox-foundation) Shell and accounts     | ![14 of 14 done](https://img.shields.io/badge/14%2F14-100%25-1a7f37) | ![Merged][merged]           | Checks in a real Plasma session moved to M14                                                                                                                                                                                                                                                                                                |
| [M03](docs/ROADMAP.md#m03-mail-operations-sorting-and-folder-management) Mail operations     | ![12 of 12 done](https://img.shields.io/badge/12%2F12-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #440](https://github.com/mikepadiernos/plasma-impresario/pull/440); destructive actions verified against a live server                                                                                                                                                                                                        |
| [M04](docs/ROADMAP.md#m04-reading-and-conversation-flow) Reading and conversations           | ![15 of 15 done](https://img.shields.io/badge/15%2F15-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #451](https://github.com/mikepadiernos/plasma-impresario/pull/451)                                                                                                                                                                                                                                                            |
| [M05](docs/ROADMAP.md#m05-search-and-indexing) Search and indexing                           | ![24 of 24 done](https://img.shields.io/badge/24%2F24-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #455](https://github.com/mikepadiernos/plasma-impresario/pull/455)                                                                                                                                                                                                                                                            |
| [M06](docs/ROADMAP.md#m06-desktop-integration-and-provider-support) Desktop integration      | ![26 of 26 done](https://img.shields.io/badge/26%2F26-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #489](https://github.com/mikepadiernos/plasma-impresario/pull/489)                                                                                                                                                                                                                                                            |
| [M07](docs/ROADMAP.md#m07-output-notifications-and-rules-automation) Rules and notifications | ![11 of 11 done](https://img.shields.io/badge/11%2F11-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #493](https://github.com/mikepadiernos/plasma-impresario/pull/493)                                                                                                                                                                                                                                                            |
| [M08](docs/ROADMAP.md#m08-settings-and-workspace-configuration) Settings and workspaces      | ![15 of 15 done](https://img.shields.io/badge/15%2F15-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #500](https://github.com/mikepadiernos/plasma-impresario/pull/500)                                                                                                                                                                                                                                                            |
| [M09](docs/ROADMAP.md#m09-themes-and-branding-foundation) Themes and branding                | ![32 of 32 done](https://img.shields.io/badge/32%2F32-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #504](https://github.com/mikepadiernos/plasma-impresario/pull/504)                                                                                                                                                                                                                                                            |
| [M10](docs/ROADMAP.md#m10-reliability-sync-and-notification-quality) Reliability and sync    | ![12 of 12 done](https://img.shields.io/badge/12%2F12-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #510](https://github.com/mikepadiernos/plasma-impresario/pull/510)                                                                                                                                                                                                                                                            |
| [M11](docs/ROADMAP.md#m11-release-readiness-and-polish) Release readiness                    | ![10 of 10 done](https://img.shields.io/badge/10%2F10-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #513](https://github.com/mikepadiernos/plasma-impresario/pull/513)                                                                                                                                                                                                                                                            |
| [M12](docs/ROADMAP.md#m12-nextcloud-and-digital-asset-management) Nextcloud                  | ![7 of 7 done](https://img.shields.io/badge/7%2F7-100%25-1a7f37)     | ![Merged][merged]           | Merged in [PR #516](https://github.com/mikepadiernos/plasma-impresario/pull/516)                                                                                                                                                                                                                                                            |
| [M13](docs/ROADMAP.md#m13-refinements) Refinements                                           | ![2 of 91 done](https://img.shields.io/badge/2%2F91-2%25-9a6700)     | ![Development][development] | In progress: M13.08 settings; [#553](https://github.com/mikepadiernos/plasma-impresario/issues/553)–[#554](https://github.com/mikepadiernos/plasma-impresario/issues/554) done, [#555](https://github.com/mikepadiernos/plasma-impresario/issues/555) in review, [#556](https://github.com/mikepadiernos/plasma-impresario/issues/556) next |
| [M14](docs/ROADMAP.md#m14-real-plasma-session-verification) Real Plasma session checks       | ![0 of 5 done](https://img.shields.io/badge/0%2F5-0%25-6e7781)       | ![Defined][defined]         | Needs a real Plasma session                                                                                                                                                                                                                                                                                                                 |
| [M15](docs/ROADMAP.md#m15-microsoft-accounts-and-exchange) Microsoft accounts                | ![0 of 24 done](https://img.shields.io/badge/0%2F24-0%25-6e7781)     | ![Backlog][backlog]         | Blocked on the Microsoft app registration ([#396](https://github.com/mikepadiernos/plasma-impresario/issues/396)); see [TODO](docs/TODO.md#m15-microsoft-milestone)                                                                                                                                                                         |

The [roadmap overview](docs/ROADMAP.md#milestones-at-a-glance) tracks every
milestone, and [pending tasks](docs/TODO.md#in-progress) record what each one
is waiting on.

## Implemented today

What works in `main` after M01–M12, grouped by area, as of 2026-11-29.
**Since** names the milestone that added the behavior, and M12+ marks changes
merged after M12. Each area ends with its limits and, folded away, how to
use it.

> [!NOTE]
>
> No row has been checked in a real Plasma session; those checks are
> [M14](docs/ROADMAP.md#m14-real-plasma-session-verification).

### Trojitá foundation

| Area               | What works                                                                    |
| ------------------ | ----------------------------------------------------------------------------- |
| Mail               | IMAP mailbox discovery, synchronization, offline modes, caching and threading |
| Folders and search | Folder navigation, search, sorting, flags and tags                            |
| Reading            | MIME alternatives, HTML rendering through Qt WebEngine and attachments        |
| Composing          | New messages, replies and forwards, local drafts and configurable delivery    |
| Plugins            | Optional password, address-book, spell-check and OpenPGP plugins              |

M01 verified that these build, install and launch with Qt 6. M04 verified
live reading, replies, forwards, attachments, drafts and failed-send recovery
against a disposable Dovecot server
([#93](https://github.com/mikepadiernos/plasma-impresario/issues/93)).

### Accounts and providers

| What works                                                                                                                        | Since | Status                                    |
| --------------------------------------------------------------------------------------------------------------------------------- | ----- | ----------------------------------------- |
| Multiple IMAP accounts in one window, each with its own settings, connection, status and stored passwords                         | M02   | ![Verified][verified]                     |
| Connection, authentication, offline and loading states in the footer and on each account's sidebar header                         | M02   | ![Verified][verified]                     |
| Folder sidebar grouped by account; clicking an account's header switches to it                                                    | M02   | ![Verified][verified]                     |
| A **Unified Inbox** row at the top of the sidebar, with two or more accounts, which the keyboard reaches with the account headers | M12+  | ![Needs verification][needs-verification] |
| Sender identities per account, with the account's default preselected and a **No identity** option                                | M02   | ![Verified][verified]                     |
| Google and Microsoft OAuth sign-in for IMAP and SMTP, chosen per account                                                          | M02   | ![Needs verification][needs-verification] |
| Actions the account's protocol cannot perform are hidden                                                                          | M02   | ![Needs verification][needs-verification] |
| Server settings found from the address when adding an account, and Gmail sign-in and settings                                     | M06   | ![Offscreen tests][offscreen]             |
| POP3 accounts download mail into a store on this computer, shown as one inbox, with server retention settings and SMTP sending    | M06   | ![Verified][verified]                     |
| JMAP accounts discover the server's capabilities, synchronize folders and messages both ways and send through the server          | M06   | ![Verified][verified]                     |

The POP3 row runs against the disposable Dovecot server
(`tools/dev-container/live-pop3.sh`) and the JMAP row against a disposable
Stalwart server (`tools/dev-container/live-jmap.sh`, run separately from
ctest). Microsoft accounts and Exchange are planned for
[M15](docs/ROADMAP.md#m15-microsoft-accounts-and-exchange).

**Limits:** [multiple accounts](docs/CAVEATS.md#multiple-accounts) (only the
active account's folders are shown) ·
[OAuth sign-in](docs/CAVEATS.md#oauth-sign-in) ·
[server settings discovery](docs/CAVEATS.md#server-settings-discovery) ·
[provider setup and Gmail](docs/CAVEATS.md#provider-setup-and-gmail) ·
[POP3](docs/CAVEATS.md#pop3-accounts) (no server folders) ·
[JMAP](docs/CAVEATS.md#jmap-accounts) (no push)

<details>
<summary>How to use it</summary>

- **Add Account**, **Rename Account**, **Remove Account** and **Account
  Settings…** are in the application menu; each account's header in the
  folder sidebar has a menu with the last three. Account Settings edits the
  account's identities, IMAP, offline and SMTP settings in its own dialog.
- **Add Account** asks for your name and address. **Find Settings** looks up
  the IMAP and SMTP servers from built-in providers, the domain's autoconfig
  file, Thunderbird's provider database, DNS records and common host names,
  without signing in. It shows where the servers came from and any provider
  guidance, and asks you to confirm servers found through unsigned DNS
  outside your mail domain. **Add Account** can also create POP3 and JMAP
  accounts. [Mail providers](docs/integrations/providers.md) explains how each
  provider signs in; on Gmail, **Archive** uses **All Mail** and the open
  message shows its labels.
- Switch accounts by clicking an account's header in the folder sidebar;
  clicking the active account's header collapses or expands its folders.
  <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>PgDown</kbd> and
  <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>PgUp</kbd> switch to the next and
  previous account and can be rebound. With two or more accounts, the
  **Unified Inbox** row above the headers shows every chosen INBOX in one
  list: click it or press <kbd>Enter</kbd> on it, and use <kbd>Up</kbd> and
  <kbd>Down</kbd> to move between it and the headers.
- All accounts connect at startup. An account with a network error, a
  missing password or failed authentication shows a warning icon on its
  sidebar header and a message in the footer, and raises one desktop
  notification.
- Removing an account deletes its settings, stored passwords and offline
  cache, but not mail on the server; removing a POP3 account also deletes the
  mail it downloaded.
- An existing configuration becomes the first account on startup. New
  profiles store passwords with QtKeychain when it is available.
- Each account has its own sender identities by default. An account can use
  the shared identities instead, or **No identity**, which starts the
  composer with an empty From address and no signature.

</details>

### Shell and navigation

| What works                                                                                                                                       | Since | Status                        |
| ------------------------------------------------------------------------------------------------------------------------------------------------ | ----- | ----------------------------- |
| Left, main and right columns and a footer; folder sidebar on either side; Compact, Wide and One At a Time layouts                                | M02   | ![Verified][verified]         |
| Attachments, Message Details, Contacts and Related Messages panels, each with its own placement                                                  | M02   | ![Verified][verified]         |
| Layout, pane sizes, row density and the selected message restored across restarts; compact and comfortable rows                                  | M02   | ![Verified][verified]         |
| An optional header above the columns with the account, folder and status                                                                         | M02   | ![Verified][verified]         |
| Special folders first with theme icons, **Go to Folder** (<kbd>Ctrl</kbd>+<kbd>J</kbd>), **Go to Next Unread Folder** and **Check for New Mail** | M03   | ![Offscreen tests][offscreen] |
| <kbd>F6</kbd> follows the screen order of panes and panels, also right to left; <kbd>Esc</kbd> returns from the reader or a panel to the list    | M04   | ![Verified][verified]         |
| Optional mail tabs, off by default, in any shell region, horizontally or vertically, restored at the next start                                  | M08   | ![Offscreen tests][offscreen] |
| Optional Vim keys, off by default, for the folder tree, message list and reader, with hints and a status indicator                               | M08   | ![Offscreen tests][offscreen] |
| Keymap export, import with a preview, undo, and following a shared keymap file                                                                   | M08   | ![Offscreen tests][offscreen] |

The [design guide](docs/philosophy/designs.md#current-interface) describes
the shell and panels in detail.

**Limits:**
[related messages and details panels](docs/CAVEATS.md#related-messages-and-message-details-panels)
· [mail tabs](docs/CAVEATS.md#mail-tabs) ·
[Vim mode and shared shortcuts](docs/CAVEATS.md#vim-mode-and-shared-shortcuts)

<details>
<summary>How to use it</summary>

- **View › Layout** chooses Compact, Wide or One At a Time, and **View ›
  Folder Sidebar Position** puts the folder tree in the left or right
  column. **View › Show Header** adds the header; it is off by default.
- **View › Embedded Panels** shows or hides each panel, hides it while empty
  and places it below the reader, in either side column or in the footer.
  Attachments is on by default; the other panels are off.
- Related Messages lists the open message's conversation and the sender's
  other mail from the loaded list. **Search the Server**, in the panel's
  search menu, also looks on the server without leaving the shown folder.
- Contacts lists everyone in the open message once, with their roles, and
  uses the address book for names, organizations and photos; nothing is
  looked up online.
- <kbd>F6</kbd> and <kbd>Shift</kbd>+<kbd>F6</kbd> move focus through the
  header, folder sidebar, quick search, message list, reader and each visible
  panel in screen order.
- The Navigation toolbar docks at the left window edge by default. The menu
  bar is hidden; open the menus from the toolbar's main menu button or turn
  the bar on with **View › Show Main Menu Bar**.
- Tabs, Vim mode and the shared keymap are set up in
  [Settings](#settings-themes-and-accessibility).

</details>

### Mail operations and triage

| What works                                                                                                                             | Since | Status                        |
| -------------------------------------------------------------------------------------------------------------------------------------- | ----- | ----------------------------- |
| The **Unified Inbox** lists the INBOX of every chosen account and acts on each message's own account                                   | M03   | ![Verified][verified]         |
| The Unified Inbox and search results keep local **Group By**, including Sender and Subject; server threading stays with single folders | M12+  | ![Offscreen tests][offscreen] |
| Archive, Move and Copy to recent folders, mark read, unread and flagged, from the menu, toolbar and keyboard                           | M03   | ![Offscreen tests][offscreen] |
| Unread, Flagged and With Attachments filters, **Group By**, relevance sorting and a view remembered per folder                         | M03   | ![Verified][verified]         |
| Select All, Thread, Similar and Invert, keyboard selection, and batch progress and errors in a notification bar                        | M03   | ![Offscreen tests][offscreen] |
| **Show Related**, fast next and previous keys, a dense processing layout and a searchable shortcut list                                | M03   | ![Offscreen tests][offscreen] |
| Two-line rows with sender initials and unread, flag and attachment indicators                                                          | M03   | ![Offscreen tests][offscreen] |
| Move to Trash with **Undo**, Delete Permanently, Empty Trash and Junk, and Rename Folder, with confirmations                           | M03   | ![Verified][verified]         |

The Unified Inbox is also under **View › Unified Inbox**
(<kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>I</kbd>); actions that only make sense
in one folder are disabled there. The grouping fix is
[#532](https://github.com/mikepadiernos/plasma-impresario/issues/532)
([PR #535](https://github.com/mikepadiernos/plasma-impresario/pull/535)).
`test_LiveImapAccounts` and `test_LiveImapPanels` exercise the Unified Inbox,
**Check for New Mail**, filters and grouping against the disposable server;
`test_LiveImapOperations` runs each destructive action and **Undo** and checks
the server's mail files.

**Limits:** [mail operations](docs/CAVEATS.md#mail-operations) ·
[read state and unread counts](docs/CAVEATS.md#read-state-and-unread-counts)

### Reading and conversations

| What works                                                                                                                                                                             | Since | Status                        |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----- | ----------------------------- |
| A bar above the reader replies, forwards, archives, trashes, flags, marks read, shows attachments, zooms and switches to plain text                                                    | M04   | ![Verified][verified]         |
| Plain text wraps at a readable width; <kbd>Space</kbd> pages through the open message and then opens the next unread one                                                               | M04   | ![Verified][verified]         |
| <kbd>Alt</kbd>+<kbd>Down</kbd> and <kbd>Alt</kbd>+<kbd>Up</kbd> step through a conversation; <kbd>Ctrl</kbd>+<kbd>.</kbd> and <kbd>Ctrl</kbd>+<kbd>,</kbd> expand and collapse threads | M04   | ![Verified][verified]         |
| Filters keep whole threads and the open message; conversation steps show replies a filter hides                                                                                        | M04   | ![Verified][verified]         |
| Replies without links join their conversation by subject within 30 days, ignoring localized prefixes and list tags                                                                     | M04   | ![Verified][verified]         |
| A message opened from a quick search shows the term in the find bar; <kbd>F3</kbd> steps through the matches                                                                           | M04   | ![Verified][verified]         |
| The remote-content bar names the blocked servers; link targets and reasons for caution show before opening, and deceptive links ask first                                              | M04   | ![Verified][verified]         |
| Parts which cannot be loaded offline are reported in the reader and load again on reconnect or **Try Again**                                                                           | M04   | ![Verified][verified]         |
| Online, a part or message which fails to load is retried once by itself before **Try Again** is offered                                                                                | M12+  | ![Offscreen tests][offscreen] |
| Message Details shows signature and decryption results, with the signer, an icon and an accessible name                                                                                | M04   | ![Offscreen tests][offscreen] |
| Plain text follows the color scheme; HTML without its own background is shown on a light page                                                                                          | M04   | ![Offscreen tests][offscreen] |
| ClamAV scanning and spam-handling hooks, junk handling and attachment warnings                                                                                                         | M06   | ![Offscreen tests][offscreen] |

`test_LiveImapPanels` and `test_LiveImapCompose` exercise the rows marked
![Verified][verified]; the conversation and <kbd>F3</kbd> keys were not
pressed live. The live security check uses a synthetic signature, so only
the unverifiable result is seen there. The automatic retry arrived with
[PR #525](https://github.com/mikepadiernos/plasma-impresario/pull/525).

**Limits:** [message security](docs/CAVEATS.md#message-security) (inline PGP
is detected but neither verified nor decrypted) ·
[reading privacy](docs/CAVEATS.md#reading-privacy) ·
[loading on demand](docs/CAVEATS.md#loading-on-demand) ·
[reader actions](docs/CAVEATS.md#reader-actions) ·
[conversations](docs/CAVEATS.md#conversations) (a search in a threaded list
splits threads) ·
[junk and attachment safety](docs/CAVEATS.md#junk-and-attachment-safety)

### Composing and sending

| What works                                                                                                                                                  | Since | Status                        |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------- | ----- | ----------------------------- |
| Replies, Reply to All but Me and Forward send from the message's account; a refused send keeps the composer open, and unsent mail reopens after a crash     | M04   | ![Verified][verified]         |
| Line breaks pasted into a subject, name or address are cleaned with a notice; Bcc stays private but is kept in Sent and drafts; Message-IDs use your domain | M06   | ![Offscreen tests][offscreen] |
| Unsent messages wait in a persistent outbox across restarts and offline periods, are never sent twice, and refused ones become drafts                       | M10   | ![Offscreen tests][offscreen] |
| A queued reply or forward marks its original message answered or forwarded once it is delivered                                                             | M12+  | ![Offscreen tests][offscreen] |

Bcc in the Sent copy and the pasted-text notice came with
[PR #526](https://github.com/mikepadiernos/plasma-impresario/pull/526).
Attaching files from file managers, other computers and Nextcloud is under
[Desktop integration](#desktop-integration) and [Nextcloud](#nextcloud).

> [!WARNING]
>
> Each refused send files another copy in Sent, and drafts do not keep
> attachments. The live compose test sends through a local sendmail script,
> so SMTP submission has not been exercised end to end. See
> [composing and sending](docs/CAVEATS.md#composing-and-sending).

**Limits:** [composing and sending](docs/CAVEATS.md#composing-and-sending) ·
[outgoing headers and Bcc](docs/CAVEATS.md#outgoing-headers-and-bcc) ·
[persistent outbox](docs/CAVEATS.md#persistent-outbox)

<details>
<summary>How to use it</summary>

- The reader names each message's account. Replies and forwards start from
  the account that received the message, and the composer can switch to
  another account beside the **From** identities. Drafts remember their
  account, and the composer warns about an account without an outgoing
  server or an identity of another account.
- When an account is offline, the composer puts the message in the outbox;
  after a failed send, **Send Later** does the same. The status bar shows how
  many messages wait, and its button opens the **Outbox** window, where a
  message can be sent, sent again after a confirmation, moved to the drafts
  or forgotten.
- Messages are sent oldest first once their account is online, also after a
  restart. A message whose send was interrupted is never sent again on its
  own: the outbox asks whether to **Send Again…** or **Move to Drafts**. A
  message the server refuses returns to the drafts with the server's reason.
- After a queued reply or forward is delivered, its original is marked
  answered or forwarded. This is best effort: it is skipped when the
  original's folder is not loaded or its UIDVALIDITY changed.

</details>

### Searching and saved searches

| What works                                                                                                                                                                  | Since | Status                        |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----- | ----------------------------- |
| Named searches per account, run in the selected folder, with folder unread counts                                                                                           | M02   | ![Verified][verified]         |
| The quick search covers the shown folder, chosen folders, a whole account or all accounts; results arrive per folder, with **Stop** and **Retry** for places that failed    | M05   | ![Verified][verified]         |
| `from:`, `subject:`, `body:`, `tag:`, `is:`, `has:attachment`, `list:`, dates and sizes, negation, `OR` and groups, and a search builder; impossible searches are explained | M05   | ![Verified][verified]         |
| Date ranges narrow any search; **Clear All** clears the search and the filters in one step and keeps the selection                                                          | M05   | ![Verified][verified]         |
| Saved searches appear in the sidebar with counts and can be edited, renamed, reordered and moved between accounts                                                           | M05   | ![Verified][verified]         |
| Mailing lists found in loaded messages can be shown, pinned as a saved search and unsubscribed from after confirming                                                        | M05   | ![Verified][verified]         |
| An opt-in local index answers searches offline and first online, with **Search Server** adding the server's results; a status dialog shows coverage, pausing and exclusions | M05   | ![Verified][verified]         |
| Downloaded attachments within a size limit are read into the index when the option is on                                                                                    | M05   | ![Verified][verified]         |
| Snippets with marked matches, relevance sorting, facets by account, folder, sender, date, attachments and tag, and a Search Results panel with **Show in Folder**           | M05   | ![Verified][verified]         |
| `mid:` links and `--message-id` open a message from the list, the index or a server search                                                                                  | M05   | ![Verified][verified]         |
| <kbd>Ctrl</kbd>+<kbd>F</kbd> moves to the quick search from the list and opens the find bar in the reader; <kbd>Esc</kbd> and <kbd>F6</kbd> move between them               | M05   | ![Verified][verified]         |
| Recent searches, and `tag:`, contact and folder suggestions while typing, both optional                                                                                     | M05   | ![Offscreen tests][offscreen] |
| **Find Saved Files** searches downloaded attachments through Baloo, following its indexed folders, or searches live                                                         | M05   | ![Offscreen tests][offscreen] |

`test_LiveImapSearch` exercises the rows marked ![Verified][verified] against
the disposable server, and `test_LiveImapPanels` the keyboard row.

The query syntax follows the advanced search of the Plasma Opus file manager
where it fits mail, so the same habits work in both; neither app needs the
other.

| Terms                                                                                                        | In Plasma Impresario                                  | In Plasma Opus                                          |
| ------------------------------------------------------------------------------------------------------------ | ----------------------------------------------------- | ------------------------------------------------------- |
| Words and `"quoted phrases"`                                                                                 | All must match, in the fields chosen in the options   | All must match, in file names                           |
| `-`, `NOT`, `AND`, `OR` and parentheses                                                                      | `AND` binds tighter than `OR`; `-(…)` negates a group | The same, but `-` before a parenthesis is a plain minus |
| `date:`, or `date` with `=`, `<`, `<=`, `>`, `>=`, and `YYYY-MM-DD`, `YYYY-MM`, `YYYY`, `today`, `yesterday` | The message's Date header                             | The modification date, also as `modified`               |
| `size` with `<`, `<=`, `>` or `>=`, and `K`, `M` or `G`                                                      | The message size, up to 4 GB                          | The file size, also with `size:`, `=` and `T`           |
| `content:` or `contents:`                                                                                    | The message text, the same as `body:`                 | The text within files                                   |
| `tag:` or `tags:`                                                                                            | A message tag, such as `tag:$label1`                  | A file tag                                              |
| `from:`, `to:`, `cc:`, `bcc:`, `subject:`, `body:`, `text:`, `list:`, `is:`, `has:attachment`                | Mail only                                             | Not available                                           |
| `name:`, `path:`, `type:`, `tagged:`, `meta:`                                                                | Not available; quote them to search for the text      | Files only                                              |

**Limits:** [search](docs/CAVEATS.md#search) (`has:attachment` follows the
top-level message type, the index holds only the mail the offline cache
keeps, and an online search of the shown folder alone still runs on the
server)

<details>
<summary>How to use it</summary>

**Searching.** The quick search above the message list searches the selected
folder on the server. **Mailbox › Find...** (<kbd>Ctrl</kbd>+<kbd>F</kbd>) or
<kbd>/</kbd> moves to it with the last query selected, and <kbd>Esc</kbd>
returns to the list; while the reader has focus, <kbd>Ctrl</kbd>+<kbd>F</kbd>
finds text in the open message instead. Words search the fields chosen in
its options menu and must all match; quote a phrase. Fields narrow a term,
such as `from:ann`, `subject:"release plan"`, `list:dev.lists.example.org`,
`tag:$label1`, `is:unread`, `has:attachment`, `date>=2026-01` or `size>2M`,
and `-` or `NOT`, `OR` and parentheses combine them. An invalid query is
explained below the field instead of being sent.

**Search Builder...** in the options menu or the **Mailbox** menu
(<kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>B</kbd>) builds the same query from
rows of field, comparison and value. The options menu also offers fuzzy
matching and a **Date** range, which narrows any query and on its own filters
the list by date.

**Places.** **Search In** widens the search to chosen folders of any account,
the whole account or all accounts; results appear in one list, labelled with
their account and folder. The status line's tooltip shows each account's
progress; **Stop** ends the search and keeps what was found, and **Retry**
searches the places that failed again.

**Results.** Each row adds a snippet around the first match, with the matched
words in bold. **Mailbox › Sorting › Relevance** puts the best matches first.
**Narrow** above the results, also under **View › Filter › Narrow Results**,
counts them by account, folder, sender, date, attachments and tag; values of
one kind are alternatives, and kinds combine. **View › Embedded Panels ›
Search Results** lists results in their own panel so the message list keeps
its folder; **Show in Folder** switches to a result's account and folder.
**Clear All**, or <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>Backspace</kbd>,
clears the query, date range, places and filters together.

**History.** The field remembers the last 20 searches and, while you type,
offers recent searches, favorite tags, contacts and folders; press
<kbd>Down</kbd> to open the list. **Remember Searches**, **Suggest While
Typing** and **Clear Search History** are in the search options.

**Saved searches.** **Save Current Search** in the search options keeps the
query with its date range and places; preset ranges stay relative. The
**Saved Searches** section below the folders shows every account's saved
searches as virtual folders with unread and total counts. Its context menu
edits a search with a preview, renames, reorders, moves or deletes it, and
repairs a search whose account or folders are gone.

**Mailing lists.** The reader's header names a message's list with its
**Post**, **Subscribe**, **Unsubscribe**, **Help**, **Archive** and **Owner**
links, each of which asks first. **Mailing Lists** in the search options
shows any list's messages, and **Pin Shown List as Saved Search** keeps that
view. `list:` matches a list's `List-Id`, or its posting address.

**Offline index.** **Index downloaded mail for searching offline**, in an
account's **Offline** settings, is off by default and downloads nothing by
itself; **Download Message Text for Offline Search...** in a folder's menu
asks before fetching missing text. Offline, searches are answered from the
index and the status line says so. **Application › Offline Search Index…**
shows coverage and pauses, resumes, rebuilds or deletes the index. Decrypted
text and downloaded attachment text are indexed only if you choose to.
Online, a search of several places or the Unified Inbox is answered from the
index first, and **Search Server** adds the server's results without
duplicates.

**Message-IDs.** A `mid:` link, or `plasma-impresario --message-id <id>`,
opens the message with that Message-ID in the running window. Listed or
indexed messages open at once; otherwise the app asks before searching every
folder on your servers.

**Saved files.** **Mailbox › Find Saved Files…** finds attachments and
messages you saved with Plasma's File Search in your file manager, starting
in the folder you last saved to. When File Search does not index that
folder, **Live Search** looks through the files there instead. **Find Saved
Copies…** in the attachment panel's menu searches for that attachment's file
name.

</details>

### Rules, notifications and activity

| What works                                                                                                                                                                       | Since | Status                        |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----- | ----------------------------- |
| Ordered rules per account and folder on senders, recipients, subject, attachments, folder, tags and junk, which move, archive, delete, flag, mark read, tag or announce new mail | M07   | ![Offscreen tests][offscreen] |
| Moving rules wait for a preview of their current version; **Apply to Folder…** asks first; rules can be made from searches and saved searches                                    | M07   | ![Offscreen tests][offscreen] |
| One updatable notification per IMAP account with **Open**, **Mark as Read** and **Delete**, per-account modes and per-folder announcements                                       | M07   | ![Offscreen tests][offscreen] |
| An **Activity** window for connections, offline text downloads, attachment scans, rules and announcements, with actions to resolve them                                          | M07   | ![Offscreen tests][offscreen] |
| Failed background work stays in the activity log with **Retry** or **Retry All Failed** until resolved                                                                           | M10   | ![Offscreen tests][offscreen] |

> [!WARNING]
>
> Rules have not been tried against a live server, and only IMAP accounts are
> covered.

**Limits:** [mail rules](docs/CAVEATS.md#mail-rules) ·
[new-mail notifications and activity](docs/CAVEATS.md#new-mail-notifications-and-activity)
· [system sleep and account notifications](docs/CAVEATS.md#system-sleep-and-account-notifications)

<details>
<summary>How to use it</summary>

- **Mail Rules…** in the application menu keeps rules in the order they run.
  Each rule covers one account or every account and the INBOX or chosen
  folders, and matches all or any of its conditions. **Preview** lists what a
  rule matches in the shown folder, and **Apply to Folder…** runs it there
  after asking. A rule that moves messages runs on new mail only after its
  current version was previewed; until then the activity log asks for a
  review.
- **Create Rule from Search…** in the **Mailbox** menu, or **Create Rule...**
  on a saved search, turns a search into a rule and previews it.
- New mail in each IMAP account is announced in one notification, updated as
  mail arrives. Mail already read, old mail moved into the INBOX and the
  conversation you are reading are left out. **Configure Notifications…**
  sets each account to every message, a summary or nothing, chooses extra
  folders, waits while the window is in use and can hide senders and
  subjects; **Notify About New Mail** on a folder turns it on there.
- The **Activity** window, from the application menu or the status bar
  button, lists events newest first, with **Retry**, **Sign In** or **Review
  Rule** where they help.

</details>

### Desktop integration

| What works                                                                                                                                              | Since | Status                        |
| ------------------------------------------------------------------------------------------------------------------------------------------------------- | ----- | ----------------------------- |
| Running in the background with a tray icon, and starting hidden after login                                                                             | M06   | ![Offscreen tests][offscreen] |
| Launcher, `mailto:`, `mid:`, file-manager, Plasma Search and notification requests go to the running window and raise it with Plasma's activation token | M06   | ![Offscreen tests][offscreen] |
| Desktop notifications and job progress, and an unread count on the task manager entry                                                                   | M06   | ![Offscreen tests][offscreen] |
| Plasma Search (KRunner) finds mail in the offline search index, when turned on                                                                          | M06   | ![Offscreen tests][offscreen] |
| **Mail Status** and **Mail Ticker** Plasma widgets, showing only what you allow                                                                         | M06   | ![Offscreen tests][offscreen] |
| At session end, open composers save their messages as drafts, and the next start reopens them                                                           | M06   | ![Offscreen tests][offscreen] |
| **Show in Folder**, opening attachments in other apps, files handed over by file managers, remote files through KIO and the portal file chooser         | M06   | ![Offscreen tests][offscreen] |
| A My Day panel with today's events, due tasks and flagged mail, and address-book names, photos and organizations                                        | M06   | ![Offscreen tests][offscreen] |
| Local data readable only by you; attachments opened elsewhere are read-only copies removed after a day                                                  | M06   | ![Offscreen tests][offscreen] |

[KDE Plasma integration](docs/integrations/kde-plasma.md) describes each hook,
and [external services](docs/integrations/external-services.md) lists every
outbound call.

> [!WARNING]
>
> These rows need a real Plasma session to confirm, which is
> [M14](docs/ROADMAP.md#m14-real-plasma-session-verification).

**Limits:** [desktop integration](docs/CAVEATS.md#desktop-integration) ·
[window activation](docs/CAVEATS.md#window-activation-for-requests) ·
[task manager count](docs/CAVEATS.md#unread-count-on-the-task-manager) ·
[Plasma Search mail](docs/CAVEATS.md#plasma-search-mail) ·
[Plasma widgets](docs/CAVEATS.md#plasma-widgets) ·
[session end](docs/CAVEATS.md#saving-unsent-messages-at-session-end) (no
attachments in those drafts) ·
[portal file chooser](docs/CAVEATS.md#portal-file-chooser) ·
[handed-over files](docs/CAVEATS.md#files-handed-over-by-file-managers) ·
[fetched files](docs/CAVEATS.md#files-fetched-from-other-computers) ·
[saved files](docs/CAVEATS.md#saved-files-in-the-file-manager) ·
[My Day](docs/CAVEATS.md#my-day-calendars-and-follow-up-mail) ·
[contacts](docs/CAVEATS.md#contacts-from-the-address-book) ·
[local data](docs/CAVEATS.md#local-data-and-opened-attachments)

<details>
<summary>How to use it</summary>

- Closing the window quits. **Settings › General › Run in the background**
  keeps mail checked with the window closed; open it again from the tray icon
  or the launcher. **Start after login** then starts it hidden.
- Windows are never pinned to a virtual desktop, Activity or screen, and
  desktop feedback never takes the focus.
- The task manager entry shows how many messages are unread in all inboxes.
  Only the number leaves the app; turn it off under **Settings › General**.
- **Settings › General › Show indexed mail in Plasma Search** lets KRunner
  match words of three or more letters in the subject or sender of indexed
  mail; choosing a result opens the message. It is off by default and works
  only while the app runs.
- **Mail Status** puts an unread badge on the panel and lists each account's
  count and state with **Compose** and **Open Plasma Impresario**. **Mail
  Ticker** scrolls or pages through the newest unread mail. **Settings ›
  General › Plasma widgets may show** chooses nothing, unread counts and
  status (the default), or also senders, or senders and subjects.
- File managers can start a message with files attached, through KDE's
  e-mail sharing or `plasma-impresario --attach <file>`; a notice in the
  composer names each file. Remote files, such as `sftp:` or `smb:` URLs, are
  fetched into a private copy with progress and **Cancel**.
- After an attachment or message is saved, the notice above the list offers
  **Show in Folder**. **Save Attachment** keeps a file that was only opened.
- Files to attach, drafts to edit and folders for saved-file search are
  chosen through the XDG desktop portal; save dialogs use the KDE dialog.
- My Day lists today's events and due or overdue tasks from KDE PIM
  calendars, then flagged and `$TODO` messages. Events with a meeting link
  offer **Join**, and **Open in Calendar** starts KOrganizer or Merkuro
  Calendar.

</details>

### Settings, themes and accessibility

| What works                                                                                                                                                              | Since | Status                                    |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----- | ----------------------------------------- |
| **Settings...** groups General, Accounts, Appearance, Theme, Reading, Composition, Privacy, Notifications, Search, Integrations, Workspaces and Keyboard in a page list | M08   | ![Offscreen tests][offscreen]             |
| Reading, message and search settings per account or folder, each explaining where an inherited value comes from                                                         | M08   | ![Offscreen tests][offscreen]             |
| Compact, Comfortable and Focus layout presets                                                                                                                           | M08   | ![Offscreen tests][offscreen]             |
| Workspaces group accounts, a notes folder and a Plasma Activity; the window can follow the current activity                                                             | M08   | ![Needs verification][needs-verification] |
| **Add to Calendar…** and **Save as Note**, off by default and explained when unavailable                                                                                | M08   | ![Offscreen tests][offscreen]             |
| Plasma's scheme and accent by default, or app-local presets, installed KDE schemes, a color editor with contrast checks, an own accent and pane tints                   | M09   | ![Offscreen tests][offscreen]             |
| KWin blur behind translucent windows, window, pane and panel opacity, and corner radii                                                                                  | M09   | ![Needs verification][needs-verification] |
| Dividers, tree lines, message cards, row striping, hover and selection styles, and colors for accounts and folders                                                      | M09   | ![Offscreen tests][offscreen]             |
| Fonts per area, compact to comfortable spacing, tab and status bar styles, and animation speed                                                                          | M09   | ![Offscreen tests][offscreen]             |
| Versioned theme profiles, import and export, exchange with Plasma Opus and a checked Qt Style Sheet; a workspace can carry a profile                                    | M09   | ![Offscreen tests][offscreen]             |
| Toolbar buttons with a menu show an accent corner marker; the tray can use a symbolic icon                                                                              | M09   | ![Offscreen tests][offscreen]             |
| Project code uses Plasma Impresario names; `PLASMA_IMPRESARIO_PROFILE` chooses the profile                                                                              | M09   | ![Offscreen tests][offscreen]             |
| High-contrast schemes suspend effects; layouts stay readable from 800x600 to 2560x1440, with large text and at 200%                                                     | M09   | ![Offscreen tests][offscreen]             |
| Accessible names, keyboard-only workflows, localization and scaled displays pass an [audit](docs/accessibility.md)                                                      | M11   | ![Offscreen tests][offscreen]             |

> [!WARNING]
>
> Activities, the calendar hand-off, Marknote, blur, Breeze and high-contrast
> schemes have not been tried in a Plasma session.

**Limits:** [settings and workspaces](docs/CAVEATS.md#settings-and-workspaces)
· [messages to calendar and notes](docs/CAVEATS.md#messages-to-calendar-and-notes)
· [themes and appearance](docs/CAVEATS.md#themes-and-appearance) ·
[accessibility and theming](docs/CAVEATS.md#accessibility-and-theming) ·
[project naming](docs/CAVEATS.md#project-naming-and-compatibility)

<details>
<summary>How to use it</summary>

- **Settings...** in the application menu reopens the group shown last.
  Under **Accounts**, reading, message and search settings can be set for one
  account or folder, including **Folder shown first**; each override says
  where the inherited value comes from and can be removed.
- **Appearance** chooses the Compact, Comfortable or Focus layout and turns
  on **Open folders and messages in tabs**, with the tab bar's region and
  orientation. **Search** chooses where searches look and which accounts are
  indexed.
- **Workspaces** groups accounts, a notes folder and a Plasma Activity; with
  **Show a workspace's account when its activity becomes current** on, the
  window follows the activity. Under **Integrations**, **Add to Calendar…**
  hands the open message to the calendar app and **Save as Note** writes it
  to a notes folder, such as Marknote's.
- **Keyboard** turns on Vim mode: `j` and `k` move, sequences such as `gt`
  switch tabs, a hint popup lists what may follow and the status bar shows
  pending keys. **Export…**, **Import…**, **Undo Import** and **Follow
  changes to a shared keymap file** carry the keys between installations; reading
  [Plasma Opus](docs/integrations/plasma-opus.md#vim-mode-and-shortcuts)'s
  keymap files waits for the two file formats to match.
- **Themes** changes how the app looks without touching the desktop. Every
  option follows Plasma until changed, and **Preview changes in the window**
  shows a change before it is saved. Its tabs are **Colours**, **Effects**,
  **Lines and Lists**, **Text and Tabs**, **Profiles** and **Stylesheet**;
  **Reset to Plasma Defaults** undoes it all. **Cards** or **Rows** in the
  density menu choose the message list style.
- Icons come from the active Plasma icon theme, with symbolic variants for
  small icons, and state colors come from the Plasma color scheme.

</details>

### Nextcloud

| What works                                                                                                                                                                        | Since | Status                                    |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----- | ----------------------------------------- |
| **Settings › Integrations › Nextcloud › Connect…** signs in through the browser or with an app password kept in encrypted storage; **Disconnect** revokes it                      | M12   | ![Verified][verified]                     |
| Folders and files are browsed without blocking mail, showing whether each folder is shared and writable                                                                           | M12   | ![Verified][verified]                     |
| **Mailbox › Browse Nextcloud…** browses the files of your Nextcloud accounts from the main window, or connects one                                                                | M12   | ![Needs verification][needs-verification] |
| The composer's **From Nextcloud…** attaches files or, with **Insert Links**, inserts their existing public links                                                                  | M12   | ![Verified][verified]                     |
| The attachment panel's **Save to Nextcloud…** saves to a writable folder and never replaces a file; a second copy gets a numbered name                                            | M12   | ![Verified][verified]                     |
| Transfers show their progress in the activity log; a failed upload offers **Retry**, and each kind of failure has its own message                                                 | M12   | ![Verified][verified]                     |
| **Send Nextcloud Links?** lists every public link in a message with its password and expiry, or says it is not one of your shares                                                 | M12   | ![Verified][verified]                     |
| KDE Online Accounts Nextcloud accounts are listed, and a link handed over by [Plasma Opus](docs/integrations/plasma-opus.md) with `--nextcloud-share` is reviewed before drafting | M12   | ![Offscreen tests][offscreen]             |

A live test runs every workflow against a disposable Nextcloud server,
including saving the attachments of a local-account message. Connecting needs
QtKeychain as the password plugin.

> [!WARNING]
>
> Nextcloud needs a connection: offline, browsing, attaching and saving fail,
> and the send check cannot verify shares. Transfers stop when their window
> closes, **Insert Links** does not create links, and the KDE Online Accounts
> backend is compile-verified only. See
> [Nextcloud files and share links](docs/CAVEATS.md#nextcloud-files-and-share-links).

### Reliability and release quality

| What works                                                                                                                                               | Since | Status                                    |
| -------------------------------------------------------------------------------------------------------------------------------------------------------- | ----- | ----------------------------------------- |
| Retries with a growing delay, offline handling, expired sign-ins and server errors recover without silently losing messages                              | M10   | ![Verified][verified]                     |
| Folder and unread counts stay consistent across accounts and concurrent changes                                                                          | M10   | ![Verified][verified]                     |
| The last 30 days of headers load first; older headers follow in small batches that wait for your actions and the outbox                                  | M10   | ![Verified][verified]                     |
| Background loading fetches at most 5,000 headers from the server per sync; cached headers do not count, and a missing header is fetched again once       | M12+  | ![Offscreen tests][offscreen]             |
| The offline search index follows CONDSTORE and QRESYNC updates and rebuilds after UIDVALIDITY changes or corruption                                      | M10   | ![Offscreen tests][offscreen]             |
| Large folders, long threads, bulk actions and attachments are measured against [workload budgets](docs/performance.md#budgets)                           | M10   | ![Verified][verified]                     |
| The test suite and live scripts run clean under [AddressSanitizer and UndefinedBehaviorSanitizer](docs/sanitizers.md)                                    | M10   | ![Verified][verified]                     |
| Every core workflow, from account setup to reply, compose, search, rules and recovery, maps to a [test](docs/e2e-coverage.md)                            | M11   | ![Verified][verified]                     |
| Nine [scripted scenarios](docs/e2e-coverage.md#desktop-scenarios) drive the installed app through AT-SPI on a virtual display, with screenshots          | M11   | ![Verified][verified]                     |
| Formatting, dependency versions, a reproducible build, the tests with coverage and static analysis pass the [release gate](docs/release-gate.md)         | M11   | ![Verified][verified]                     |
| [Release criteria](docs/RELEASE.md), known issues, a triage of every open caveat, and install, upgrade and security guidance                             | M11   | ![Verified][verified]                     |
| On Ubuntu 24.04 and later the installer adds an [AppArmor profile](docs/INSTALL.md#renderer-sandbox-on-ubuntu) instead of disabling the renderer sandbox | M11   | ![Needs verification][needs-verification] |

M10 is the [stabilization gate](docs/stabilization-gate.md) before broader
product expansion; the header limit came with
[PR #528](https://github.com/mikepadiernos/plasma-impresario/pull/528).

> [!WARNING]
>
> The gates run headless against fake and disposable local servers, not real
> providers, and ThreadSanitizer is not run. The desktop scenarios use plain
> Qt on a virtual display, and the AppArmor profile is untried on Ubuntu;
> both are checked in [M14](docs/ROADMAP.md#m14-real-plasma-session-verification).

**Limits:** [read state and unread counts](docs/CAVEATS.md#read-state-and-unread-counts)
· [background header loading](docs/CAVEATS.md#background-header-loading) ·
[performance](docs/CAVEATS.md#performance-and-resource-use) ·
[sanitizers](docs/CAVEATS.md#sanitizers-and-data-races) ·
[release gate scope](docs/CAVEATS.md#release-gate-scope)

## Command line

| Option                      | Effect                                                                                     |
| --------------------------- | ------------------------------------------------------------------------------------------ |
| `-m`, `--mainwindow`        | Show the main window, the default when no option is given                                  |
| `-p`, `--profile <name>`    | Use a separate configuration with its own accounts                                         |
| `-c`, `--compose`           | Open the composer                                                                          |
| `mailto:…`                  | Open the composer with the address and fields prefilled                                    |
| `--attach <file>`           | Open the composer with this file attached; may be given more than once                     |
| `--message-id <id>`         | Open the message with this Message-ID                                                      |
| `mid:…`                     | Open the message named by a `mid:` URL                                                     |
| `--nextcloud-share <link>`  | Show a Nextcloud share link and who can open it, then put it into a new e-mail if accepted |
| `-a`, `--addressbook`       | Open the address book, when a plugin provides one                                          |
| `-l`, `--log-to-disk`       | Log IMAP traffic to disk from startup                                                      |
| `--background`              | Start without the window, when running in the background is on                             |
| `--reset-appearance`        | Reset the theme options to Plasma's defaults before starting                               |
| `--no-workspace-appearance` | Start without workspaces' theme profiles and overrides                                     |
| `-v`, `--version`           | Print the version                                                                          |

Run `plasma-impresario --help` for the full list. Requests go to the running
window of the same profile when there is one.

## Build and run

> [!TIP]
>
> The quickest route is the installer, which checks dependencies, builds and
> installs into `~/.local`:
>
> ```bash
> ./install.sh
> ```
>
> The [installation guide](docs/INSTALL.md) covers supported platforms,
> per-distribution packages, [installer options](docs/INSTALL.md#options),
> updating, uninstalling and troubleshooting.

**Requirements:** CMake, Ninja, a C++20 compiler, Qt 6.7 or later and KDE
Frameworks 6.26 or later. [Requirements by
distribution](docs/INSTALL.md#requirements-by-distribution) lists the
packages, and the [compatibility baseline](docs/philosophy/compatibility.md)
the optional plugins.

To build and test by hand:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
./build/plasma-impresario
```

Tests are built by default (`BUILD_TESTING=ON`), and the build always uses
Qt 6.

> [!WARNING]
>
> Qt WebEngine is on by default (`WITH_WEBENGINE=ON`). A build without it
> (`-DWITH_WEBENGINE=OFF` or `./install.sh --without-webengine`) cannot
> display message contents.

On hosts without Plasma, such as macOS, build and test in the headless Fedora
container under `tools/dev-container/`; see
[building outside Plasma](CONTRIBUTING.md#building-outside-plasma). The
[stabilization gate](docs/stabilization-gate.md) runs the full set of checks
there. Desktop integration still needs a real Plasma session.

## Product direction

The [roadmap](docs/ROADMAP.md) puts reliable mail and account boundaries
first, then search, desktop and provider integration, automation, settings,
themes and release quality. Real Plasma session checks run alongside as M14.

```mermaid
flowchart TD
    A[M01-M04 foundations: baseline, shell and accounts, operations, reading] --> B[M05-M08 search, desktop integration, providers, automation and settings, merged]
    B --> C[M09 themes and branding, merged]
    C --> D[M10 reliability and the stabilization gate, merged]
    D --> H[M11 release readiness and the release gate, merged]
    H --> I[M12 Nextcloud files and share links, merged]
    I --> F[M13 refinements]
    F --> E[M15 Microsoft accounts and Exchange]
    A -.-> G[M14 real Plasma session checks]
```

[Plasma Opus](docs/integrations/plasma-opus.md) is the companion file
manager. The two apps share themes through theme profiles and match their Vim
mode settings, whose keymap files are not yet interchangeable, and are planned to share file dialogs and
workspace context. The [scope](docs/philosophy/scope.md) sets the product
boundaries.

## Documentation

| Start with                                          | For                                                                                 |
| --------------------------------------------------- | ----------------------------------------------------------------------------------- |
| [Documentation hub](docs/README.md)                 | Every guide, grouped by purpose                                                     |
| [Installation](docs/INSTALL.md)                     | Supported platforms, installer options, updates, data locations and troubleshooting |
| [Security policy](SECURITY.md)                      | Supported versions, private vulnerability reports and security posture              |
| [Roadmap](docs/ROADMAP.md)                          | Milestones, status and issue links                                                  |
| [Interface design](docs/philosophy/designs.md)      | The current shell and the planned Plasma Impresario design                          |
| [Pending tasks](docs/TODO.md)                       | Blockers, verification records and handoffs                                         |
| [Release readiness](docs/RELEASE.md)                | Release criteria, known issues and the caveat triage                                |
| [Bugs](docs/BUGS.md) and [caveats](docs/CAVEATS.md) | Reported issues, limitations and security guidance                                  |
| [Contributing](CONTRIBUTING.md)                     | Development workflow, documentation style and the dev container                     |

## Application icon

The [application icon](src/icons/plasma-impresario.svg) combines an envelope
with the Plasma Opus golden spiral. The application and its desktop entry use
it.

## License

Plasma Impresario keeps Trojitá's license: GPL version 2, or (at your option)
version 3 or any later version accepted by the membership of KDE e.V. See
[LICENSE](LICENSE).

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[completed]: https://img.shields.io/badge/Completed-2da44e
[defined]: https://img.shields.io/badge/Defined-57606a
[development]: https://img.shields.io/badge/Development-9a6700
[merged]: https://img.shields.io/badge/Merged-8250df
[needs-verification]: https://img.shields.io/badge/Needs_verification-0969da
[offscreen]: https://img.shields.io/badge/Offscreen_tests-0969da
[verified]: https://img.shields.io/badge/Verified-1a7f37
