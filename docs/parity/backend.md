# IMAP sync and account operations

**[Documentation](../README.md)** · **[Roadmap](../ROADMAP.md)** ·
**[Caveats](../CAVEATS.md)** · **[UI parity](ui.md)**

This page records the backend reference patterns Plasma Impresario aims for and
checks the current backend against them. Trojitá is the primary reference for
protocol behavior; Kontact is a secondary reference for desktop integration and
account ergonomics. Statuses were re-verified against `src/` on 2026-11-29.

> [!IMPORTANT]
>
> The parity sections are **reference targets, not current behavior**. Only the
> [current baseline](#current-baseline) describes what the code does today. The
> [roadmap](../ROADMAP.md) is the source of truth for planned work, and
> [caveats](../CAVEATS.md) for the limitations of what exists.

| Badge                                     | Meaning                                                                      |
| ----------------------------------------- | ---------------------------------------------------------------------------- |
| ![Exists][exists]                         | In `main` and covered by QtTest, synthetic-server or live tests              |
| ![Needs verification][needs-verification] | Exists, but a real provider or Plasma session check is still pending         |
| ![Limitation][limitation]                 | Exists with a documented limitation                                          |
| ![Planned][planned]                       | A roadmap target that is not implemented yet                                 |
| ![Blocked][blocked]                       | Planned, but waiting on an outside dependency recorded in [TODO](../TODO.md) |

## Contents

- [Current baseline](#current-baseline)
- [Reference hierarchy](#reference-hierarchy)
- [Core implementation standards](#core-implementation-standards)
- [Account and connection behavior](#account-and-connection-behavior)
- [Sync and retrieval expectations](#sync-and-retrieval-expectations)
- [Search, metadata and performance](#search-metadata-and-performance)
- [Parity checklist](#parity-checklist)

## Current baseline

The IMAP parser, tasks and models live in `src/Imap/` (`Parser/`, `Tasks/`,
`Model/`), separate from the widgets in `src/Gui/`. The server remains the
canonical mailbox. POP3 and JMAP accounts keep their mail in a
`LocalMail::Store` that the mail views read like an IMAP account.

| Area                          | Status                                    | Current behavior                                                                                                                                                                                                                                                                                                                                                                                                                                              | Source                                                                         |
| ----------------------------- | ----------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------ |
| Synchronization               | ![Exists][exists]                         | Incremental; message metadata and MIME structure are separate from lazily fetched parts                                                                                                                                                                                                                                                                                                                                                                       | `src/Imap/Tasks/`, `src/Imap/Model/`                                           |
| Background header sync        | ![Exists][exists]                         | The last 30 days of headers load first and older headers follow in small background batches, after the user's changes and the outbox; M10 ([#379](https://github.com/mikepadiernos/plasma-impresario/issues/379)); see [caveat](../CAVEATS.md#background-header-loading)                                                                                                                                                                                      | `src/Imap/Model/HeaderBackfill.cpp`                                            |
| Caching                       | ![Exists][exists]                         | Memory, SQL and on-disk part caches retain metadata and fetched parts, with configurable offline cache behavior                                                                                                                                                                                                                                                                                                                                               | `MemoryCache`, `SQLCache`, `DiskPartCache`                                     |
| IMAP features                 | ![Exists][exists]                         | IDLE, threading, server-side search, offline mode, reconnect handling and mailbox operations have implementation and QtTest coverage                                                                                                                                                                                                                                                                                                                          | [`tests/Imap/`](../../tests/Imap/)                                             |
| Multiple accounts             | ![Exists][exists]                         | `AccountRegistry` gives each account its own settings; each account has its own `ImapAccess`, models and connection-status tracking; see [caveat](../CAVEATS.md#multiple-accounts)                                                                                                                                                                                                                                                                            | `src/Common/AccountRegistry.cpp`, `src/Common/AccountStatus.cpp`               |
| Profiles                      | ![Exists][exists]                         | `--profile` selects a separate configuration, each with its own accounts                                                                                                                                                                                                                                                                                                                                                                                      | `src/Gui/main.cpp`                                                             |
| Account capabilities          | ![Exists][exists]                         | `AccountCapabilities` describes which operations IMAP, POP3 and JMAP accounts support; `CapabilityActionGate` hides actions the active account cannot perform ([#215](https://github.com/mikepadiernos/plasma-impresario/issues/215))                                                                                                                                                                                                                         | `src/Imap/Model/AccountCapabilities.cpp`                                       |
| POP3 accounts                 | ![Limitation][limitation]                 | `Pop3::FetchJob` downloads into a `LocalMail::Store`; `Gui::Pop3Fetcher` checks on a timer. Tested against a scripted server and Dovecot; M06.05 ([#216](https://github.com/mikepadiernos/plasma-impresario/issues/216)); see [caveat](../CAVEATS.md#pop3-accounts)                                                                                                                                                                                           | `src/Pop3/FetchJob.cpp`, `src/LocalMail/`, `src/Gui/Pop3Fetcher.cpp`           |
| JMAP accounts                 | ![Limitation][limitation]                 | `Jmap::SyncJob` synchronizes a `LocalMail::Store` both ways and `Jmap::Submission` sends, driven by `Gui::JmapSyncer`. Tested against an in-memory server and Stalwart; M06.05 ([#217](https://github.com/mikepadiernos/plasma-impresario/issues/217)); see [caveat](../CAVEATS.md#jmap-accounts) and [Mail providers](../integrations/providers.md#jmap)                                                                                                     | `src/Jmap/`, `src/Gui/JmapSyncer.cpp`                                          |
| Virus and spam scanning hooks | ![Exists][exists]                         | An optional ClamAV scan through a local `clamd` socket before **Open**, and junk handling from IMAP keywords; merged with M06.06 ([#44](https://github.com/mikepadiernos/plasma-impresario/issues/44)); see [caveats](../CAVEATS.md)                                                                                                                                                                                                                          | `src/UiUtils/ClamdScanner.cpp`, `src/Gui/MailSafetyPrompt.cpp`                 |
| Rules engine                  | ![Limitation][limitation]                 | Rules match sender, subject, attachment, folder and tags; they move, flag, archive, tag and notify, with a match preview and failure reports; M07 ([#46](https://github.com/mikepadiernos/plasma-impresario/issues/46), [#112](https://github.com/mikepadiernos/plasma-impresario/issues/112)); see [caveat](../CAVEATS.md#mail-rules)                                                                                                                        | `src/UiUtils/MailRules.cpp`, `src/Gui/MailAutomation.cpp`                      |
| Outgoing mail                 | ![Exists][exists]                         | SMTP, IMAP submission or sendmail                                                                                                                                                                                                                                                                                                                                                                                                                             | `src/MSA/`                                                                     |
| Persistent outbox             | ![Limitation][limitation]                 | Sending and draft saves queue in an outbox that survives restarts and offline periods and never sends twice; M10 ([#378](https://github.com/mikepadiernos/plasma-impresario/issues/378)); see [caveat](../CAVEATS.md#persistent-outbox)                                                                                                                                                                                                                       | `src/Composer/Outbox.cpp`                                                      |
| Connection methods            | ![Exists][exists]                         | Cleartext, STARTTLS, TLS, or a process-backed connection that wraps a user-configured transport                                                                                                                                                                                                                                                                                                                                                               | `src/Common/ConnectionMethod.h`                                                |
| Credentials                   | ![Limitation][limitation]                 | Password plugins: QtKeychain (default for new profiles, optional at build time) or cleartext in `QSettings`; see [security](../CAVEATS.md#security-and-data-protection)                                                                                                                                                                                                                                                                                       | `src/Plugins/QtKeyChain/`, `src/Plugins/ClearTextPassword/`                    |
| OAuth sign-in                 | ![Needs verification][needs-verification] | XOAUTH2 and OAUTHBEARER for IMAP and SMTP with Google and Microsoft ([#218](https://github.com/mikepadiernos/plasma-impresario/issues/218)); live provider sign-in is pending in [M14](../ROADMAP.md#m14-real-plasma-session-verification); see [OAuth caveats](../CAVEATS.md#oauth-sign-in)                                                                                                                                                                  | `src/OAuth/`                                                                   |
| Nextcloud                     | ![Exists][exists]                         | Attachments from and to Nextcloud, share links and saved files; M12 ([#31](https://github.com/mikepadiernos/plasma-impresario/issues/31)); see [caveat](../CAVEATS.md#nextcloud-files-and-share-links)                                                                                                                                                                                                                                                        | `src/Nextcloud/`                                                               |
| Live server tests             | ![Exists][exists]                         | Opt-in tests run against disposable, loopback-only servers with synthetic users in the development container: `test_LiveImap`, `test_LiveImapAccounts`, `test_LiveImapCompose`, `test_LiveImapOperations`, `test_LiveImapPanels`, `test_LiveImapSearch`, `test_LiveImapWorkloads`, `test_LiveNextcloud`, `test_LivePop3` and `test_LiveJmap`. They are built but not registered with CTest; see [live verification](../TODO.md#live-verification-environment) | `tests/*/test_Live*.cpp`, [`tools/dev-container/`](../../tools/dev-container/) |

Not yet implemented:

| Area                                | Status              | Tracking                                                                                                                                                                                                                                 |
| ----------------------------------- | ------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Outlook, Microsoft 365 and Exchange | ![Blocked][blocked] | [M15](../ROADMAP.md#m15-microsoft-accounts-and-exchange) ([#388](https://github.com/mikepadiernos/plasma-impresario/issues/388)); see [TODO](../TODO.md#m15-microsoft-milestone) and the [Microsoft guide](../integrations/microsoft.md) |
| Sign-in check before saving         | ![Planned][planned] | A real IMAP and SMTP sign-in with failures explained by stage; [M13.03](../ROADMAP.md#m13-refinements) ([#382](https://github.com/mikepadiernos/plasma-impresario/issues/382))                                                           |
| Undoable moves and deletions        | ![Planned][planned] | Applied locally at once and sent after a short delay; [M13.04](../ROADMAP.md#m13-refinements) ([#383](https://github.com/mikepadiernos/plasma-impresario/issues/383))                                                                    |

## Reference hierarchy

### Primary: Trojitá

Trojitá is the authoritative baseline for IMAP correctness and the desktop-mail
data model because it is built around protocol fidelity, local mail operations
and efficient communication with remote mail stores.

Parity targets:

- IMAP account handling is explicit, reliable and easy to reason about.
- Folder discovery and mailbox enumeration work across common server
  implementations.
- Sync favors correctness and incremental updates over aggressive
  re-downloading.
- Message retrieval and state updates preserve server semantics such as flags,
  threading context and folder state.
- Mail operations stay stable with large accounts and imperfect network
  conditions.

### Secondary: Kontact suite

The Kontact suite is the KDE desktop reference for account integration and
user-visible mail behavior around the client core.

Parity targets:

- Account setup and state feel native to a KDE desktop.
- The backend supports desktop-style account management and system-level
  integration without compromising IMAP reliability.
- Error states and recovery paths are understandable to users working in a
  broader KDE workflow.
- Mail operations meet the expectations of a mature personal information
  manager, even though the backend stays intentionally focused.

## Core implementation standards

- Prefer explicit IMAP state handling over implicit assumptions about server
  behavior.
- Design sync as incremental and resumable, with clear handling for reconnects
  and transient failures.
- Track message metadata and folder status so it stays stable across partial
  updates.
- Treat search, indexing and folder scans as performance-sensitive features that
  must not slow normal mail flow.
- Keep failure states actionable: connection errors, authentication failures and
  retry windows are visible and explainable.

## Account and connection behavior

- Support standard IMAP account setup with secure transport defaults and clear
  encryption expectations.
- Handle authentication failures distinctly from server availability problems.
- Preserve mailbox structure and synchronization state across reconnects.
- Separate temporary transport issues from permanent account configuration
  problems.
- Retry with sensible backoff without creating duplicate or conflicting mail
  operations.

## Sync and retrieval expectations

- Update folders incrementally rather than re-fetching the entire mailbox.
- Fetch efficiently and avoid full-body downloads for summary views.
- Reconcile flag changes, folder moves and deletion state carefully with server
  state.
- Keep large mail stores usable through bounded fetches, selective updates and
  graceful degradation.

## Search, metadata and performance

- Keep folder metadata trustworthy during partial sync and reconnects.
- Support fast local discovery through search indexing without sacrificing
  correctness.
- Avoid pathological behavior in large-folder operations and keep UI feedback
  responsive.
- Degrade gracefully under latency, server lag or throttling.

## Parity checklist

| Item                                        | Status                                    | Current state                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    |
| ------------------------------------------- | ----------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| Confirm supported authentication paths      | ![Needs verification][needs-verification] | Password and OAuth sign-in work in tests ([#218](https://github.com/mikepadiernos/plasma-impresario/issues/218)); live provider sign-in is pending in [M14](../ROADMAP.md#m14-real-plasma-session-verification)                                                                                                                                                                                                                                                                                                                                  |
| Document the account setup flow             | ![Exists][exists]                         | Account setup ([#78](https://github.com/mikepadiernos/plasma-impresario/issues/78)) and provider discovery ([#372](https://github.com/mikepadiernos/plasma-impresario/issues/372)) are merged and exercised by `test_LiveImap` and `test_LiveImapAccounts`; the [Mail providers](../integrations/providers.md) guide describes setup per provider                                                                                                                                                                                                |
| Capture connection and retry failure states | ![Exists][exists]                         | The status bar and sidebar account headers report connection, offline and authentication states ([#79](https://github.com/mikepadiernos/plasma-impresario/issues/79)); [M10](../ROADMAP.md#m10-reliability-sync-and-notification-quality) hardened retries and recovery ([#51](https://github.com/mikepadiernos/plasma-impresario/issues/51), [#129](https://github.com/mikepadiernos/plasma-impresario/issues/129))                                                                                                                             |
| Define mailbox synchronization expectations | ![Exists][exists]                         | [M10](../ROADMAP.md#m10-reliability-sync-and-notification-quality) is merged: folder sync stability ([#127](https://github.com/mikepadiernos/plasma-impresario/issues/127)), consistent counts across accounts ([#130](https://github.com/mikepadiernos/plasma-impresario/issues/130)), the outbox and background header sync; per-account sync progress is ![Planned][planned] in [M13.03](../ROADMAP.md#m13-refinements) ([#160](https://github.com/mikepadiernos/plasma-impresario/issues/160))                                               |
| Assess folder discovery and metadata        | ![Needs verification][needs-verification] | Covered against Dovecot, Stalwart and scripted servers only; other server implementations have not been assessed                                                                                                                                                                                                                                                                                                                                                                                                                                 |
| Review large-folder performance             | ![Exists][exists]                         | [Workload budgets](../quality/performance.md#budgets) and `test_LiveImapWorkloads` measure large mailboxes, long threads and bulk actions ([#52](https://github.com/mikepadiernos/plasma-impresario/issues/52), [#131](https://github.com/mikepadiernos/plasma-impresario/issues/131)); see [caveat](../CAVEATS.md#performance-and-resource-use)                                                                                                                                                                                                 |
| Respect KDE-native account integration      | ![Needs verification][needs-verification] | [M06](../ROADMAP.md#m06-desktop-integration-and-provider-support) desktop integration and KDE Online Accounts for Nextcloud ([#31](https://github.com/mikepadiernos/plasma-impresario/issues/31)) are merged; mail account settings stay in `QSettings` while app settings use KConfig, and no roadmap item moves them. Credential handling is refined in [M13.07](../ROADMAP.md#m13-refinements) ([#181](https://github.com/mikepadiernos/plasma-impresario/issues/181)); see the [KDE Plasma integration guide](../integrations/kde-plasma.md) |

[blocked]: https://img.shields.io/badge/Blocked-cf222e
[exists]: https://img.shields.io/badge/Exists-1a7f37
[limitation]: https://img.shields.io/badge/Limitation-bc4c00
[needs-verification]: https://img.shields.io/badge/Needs_verification-0969da
[planned]: https://img.shields.io/badge/Planned-6e7781
