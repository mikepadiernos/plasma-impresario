# Refinement acceptance and regression map

**[Documentation](../README.md)** ·
**[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Refinements](README.md)** ·
**[Cross-product quality](00-cross-product-quality.md)** ·
**[Workflow inventory](../quality/workflow-inventory.md)** ·
**[End-to-end coverage](../quality/e2e-coverage.md)**

This map gives each M13 refinement area the offscreen tests and live checks
that guard it, the commands that rerun them, and their latest result. It is the
record for
[#143](https://github.com/mikepadiernos/plasma-impresario/issues/143):
reproducible acceptance results and regression coverage for each refinement
area. Each refinement plan owns its acceptance criteria; this page only says how
they are checked today.

Legend: ![Pass][pass] every check passed · ![Known failures][known] passed
except for open bugs · ![Excluded][excluded] left out of the run, with the
reason · ![Not run][not-run] not run, with the reason

> [!IMPORTANT]
>
> Every result here comes from the development container, with plain Qt and no
> Plasma session. Passing tests do not show that a workflow feels right in
> Plasma; that is
> [M14: Real Plasma session verification](../ROADMAP.md#m14-real-plasma-session-verification).

## How the map is kept honest

Each area below has one `ctest -R` command. `test_AcceptanceMap` runs
`tools/check-acceptance-map.py`, which lists the build's ctest entries and
fails when an entry matches no area or more than one, so a new test cannot be
added without deciding which area it guards. An area with no tests in a build
is only reported, because optional dependencies turn groups of tests off.

To rerun one area, configure and build as in the
[contributing guide](../../CONTRIBUTING.md#building-and-testing), then run its command with
`QT_QPA_PLATFORM=offscreen`. To summarize a full run by area:

```sh
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-junit ctest-all.xml
tools/check-acceptance-map.py --map docs/refinements/acceptance.md \
    --results build/ctest-all.xml --build-dir build
```

Live checks start disposable servers with synthetic accounts and data; see
[how to run](../quality/e2e-coverage.md#how-to-run) and the
[live test slots](../quality/e2e-coverage.md#live-test-slots).

## Latest results

Recorded on 2026-12-01 on `feature/m13-refinements`, built from `09c78fc6`
with the [hardening flags](../quality/security-review.md#binary-hardening) in
the development container: Fedora 44 on aarch64 under colima, Qt 6.11.2 and
KDE Frameworks 6.32.0. These are the final results for M13.01
([#20](https://github.com/mikepadiernos/plasma-impresario/issues/20)): the full
offscreen run and every live check below were run again on this build. The
offscreen run, `ctest -j2 -E Cryptography_PGP`, ran 270 of the 271 entries:
267 passed and 3 failed, all three open bugs. `test_PlasmaOpusInterop` is in
M13.01; without `PLASMA_OPUS_INTEROP` it is skipped and counts as passed, and
the exchange script runs it against Plasma Opus. Two intermittent failures
seen earlier have not recurred: one `test_AccessibilityAudit` crash in
`dialogControlsHaveNames` before `fbc638c7`, and one
`explainsSearchesTheServerCannotRun` failure without ESEARCH on `489d43fd`.

Rerun on 2026-12-02 after the acceptance-map and external-register fixes:
`ctest -E PGP` in the same container ran 279 entries and 276 passed. The three
failures are the open bugs listed below. The M13.02 row now counts
`test_FollowedThemeWatcher`, which passes, so it reads 34 of 35.

| Area                                                                                       | Offscreen tests      | Live checks                                          | Result                   |
| ------------------------------------------------------------------------------------------ | -------------------- | ---------------------------------------------------- | ------------------------ |
| [M13.01: Cross-product quality](#m1301-cross-product-quality)                              | 21 of 21             | Compose 9 of 9, workloads 1 of 1, Plasma Opus 8 of 8 | ![Pass][pass]            |
| [M13.02: Shell and interaction](#m1302-shell-and-interaction)                              | 34 of 35             | Panels 1 of 1                                        | ![Known failures][known] |
| [M13.03: Accounts, sync and storage](#m1303-accounts-sync-and-storage)                     | 66 of 67             | Accounts 4 of 4, POP3 5 of 5, JMAP 6 of 6            | ![Known failures][known] |
| [M13.04: Mail organization and triage](#m1304-mail-organization-and-triage)                | 32 of 32             | Operations 1 of 1, compose 9 of 9                    | ![Pass][pass]            |
| [M13.05: Reading, composition and attachments](#m1305-reading-composition-and-attachments) | 30 of 30             | Compose 9 of 9, panels 1 of 1                        | ![Pass][pass]            |
| [M13.06: Search, sorting and automation](#m1306-search-sorting-and-automation)             | 28 of 28             | Search 11 of 11, compose 9 of 9                      | ![Pass][pass]            |
| [M13.07: Security and privacy](#m1307-security-and-privacy)                                | 15 of 15, 1 left out | ClamAV 1 of 1, desktop 10 of 10                      | ![Excluded][excluded]    |
| [M13.08: Settings and notifications](#m1308-settings-and-notifications)                    | 17 of 17             | Compose 9 of 9, desktop 10 of 10                     | ![Pass][pass]            |
| [M13.09: Desktop, services and assets](#m1309-desktop-services-and-assets)                 | 20 of 21             | Nextcloud 11 of 11, desktop 10 of 10                 | ![Known failures][known] |
| [M13.10: Calendar and contacts](#m1310-calendar-and-contacts)                              | 3 of 3               | Panels 1 of 1                                        | ![Pass][pass]            |
| [M13.11: Notes, journal and workspaces](#m1311-notes-journal-and-workspaces)               | 2 of 2               | None                                                 | ![Pass][pass]            |

Live results:

| Live check                                                          | Slots    | Result              |
| ------------------------------------------------------------------- | -------- | ------------------- |
| `tools/dev-container/live-imap-compose.sh`                          | 9 of 9   | ![Pass][pass]       |
| `tools/dev-container/live-imap-accounts.sh`                         | 4 of 4   | ![Pass][pass]       |
| `tools/dev-container/live-imap-operations.sh`                       | 1 of 1   | ![Pass][pass]       |
| `tools/dev-container/live-imap-panels.sh`                           | 1 of 1   | ![Pass][pass]       |
| `tools/dev-container/live-imap-search.sh`                           | 11 of 11 | ![Pass][pass]       |
| `tools/dev-container/live-imap-workloads.sh`                        | 1 of 1   | ![Pass][pass]       |
| `tools/dev-container/live-pop3.sh`                                  | 5 of 5   | ![Pass][pass]       |
| `tools/dev-container/live-jmap.sh`, Stalwart 0.11.8                 | 6 of 6   | ![Pass][pass]       |
| `tools/dev-container/live-nextcloud.sh`, Nextcloud 34.0.6           | 11 of 11 | ![Pass][pass]       |
| `tools/dev-container/live-clamd.sh`                                 | 1 of 1   | ![Pass][pass]       |
| `tools/dev-container/e2e-scenarios.sh`, desktop scenarios           | 10 of 10 | ![Pass][pass]       |
| `tools/dev-container/plasma-opus-interop.sh`, Plasma Opus `dc34d2e` | 8 of 8   | ![Pass][pass]       |
| `test_LiveImap::authenticationFailureAndRecovery`                   | 0 of 1   | ![Not run][not-run] |

`test_LiveImap` has no script; it needs an IMAPS server whose port is given in
`PLASMA_TEST_IMAPS_PORT`, as in the
[live verification environment](../TODO.md#live-verification-environment).
`live-imap-search.sh` runs two of its slots a second time after restarting the
server without ESEARCH, so it reports 13 slot runs for 11 slots.

The three failures are open bugs, unchanged by M13.01:

| Test                                              | Area   | Bug                                                                   |
| ------------------------------------------------- | ------ | --------------------------------------------------------------------- |
| `test_MainWindowAccounts_focusFollowsScreenOrder` | M13.02 | [#540](https://github.com/mikepadiernos/plasma-impresario/issues/540) |
| `test_Imap_HeaderBackfill`                        | M13.03 | [#539](https://github.com/mikepadiernos/plasma-impresario/issues/539) |
| `test_ApplicationIconInstall`                     | M13.09 | [#541](https://github.com/mikepadiernos/plasma-impresario/issues/541) |

## Areas

### M13.01: Cross-product quality

Plan: [00 Cross-product quality](00-cross-product-quality.md). The quality
gates themselves, the installer, command-line handling and shared helpers.

```sh
ctest --test-dir build -R '^test_(WorkflowInventory|AcceptanceMap|LegacyPatterns|ArchitectureBoundaries.*|StartupTrace|StartupBenchmark|Installer|CommandLine.*|PlasmaOpusInterop|algorithms|RingBuffer|QaimDfsIterator|prettySize|Formatting)$'
```

Live: `live-imap-compose.sh` for the first-start-to-reply flow and
`live-imap-workloads.sh` for large mailboxes, measured in
[performance](../quality/performance.md). Release checks beyond tests are in the
[release gate](../quality/release-gate.md).

### M13.02: Shell and interaction

Plan: [01 Shell and interaction](01-shell-and-interaction.md). Panes, layouts,
tabs, density, focus order, keyboard flow and accessibility.

```sh
ctest --test-dir build -R '^test_(DensityMenu|EmbeddedPanels|FollowedThemeWatcher|SectionHeader|VimMode|Accessibility|AccessibilityAudit|MainWindowDensity.*|MainWindowTabs|MailTabs|LayoutReadability.*|ShellLayoutCoordinator|Keymap|ShortcutOverview|MainWindowAccounts_(focus.*|escapeReturnsToMessageList|findMovesToSearchOrFindsInMessage|accountsSwitchFromTheKeyboard|shortcutOverviewAndSelectionOffline)|MainWindowShell_(header.*|legacy.*|capabilityGateHidesOnlyUnsupportedActions|unsupportedActionsFollowTheActiveAccount|everyVisibleControlHasAnAccessibleName|sidebarShowsHeadersOnlyForSeveralAccounts|sidebarGroupsAccountsInTheWindow|sidebarHeaderMenuActsOnItsAccount|navigationToolbar.*))$'
```

Live: `live-imap-panels.sh` for embedded panels against live messages.

### M13.03: Accounts, sync and storage

Plan: [02 Accounts, sync and storage](02-accounts-sync-and-storage.md).
Account setup and settings, authentication, IMAP, POP3 and JMAP sync, offline
recovery, caches and local storage.

```sh
ctest --test-dir build -R '^test_(AddAccountDialog|AccountSettingsDialog_.*|Account(Cache|Capabilities|Registry|Identities|Status|StatusMonitor)|SenderIdentitiesModel|RetryBackoff|OAuth|ServerDiscovery|SqlCache|LocalMailMime|LocalMailStore|LocalImapServer|Pop3Fetch|Jmap.*|SleepMonitor|Imap_(DisappearingMailboxes|Idle|LowLevelParser|Message|Model|MsgPartNetAccessManager|Parser_parse|Parser_write|Responses|SelectedMailboxUpdates|Tasks_.*|BodyParts|Offline|Reliability|HeaderBackfill|Workloads)|MainWindowAccounts_(migratesSingleProfileIntoFirstAccount|switchingKeepsAccountsIndependent|backgroundAccountStatusIsShown|systemSleepReachesEveryAccount|removingAccountDeletesItsSettingsAndPasswords|identitiesFollowTheAccount|newAccountsStartWithoutIdentities|oauthAccountsOfferSignIn)|MainWindowShell_accountStatusCombinesItsConnections)$'
```

Live: `live-imap-accounts.sh`, `live-pop3.sh` and `live-jmap.sh`.
`test_LiveImap` covers a failed sign-in and recovery but was not run.

### M13.04: Mail organization and triage

Plan: [03 Mail organization and triage](03-mail-organization-and-triage.md).
Folders, tags, the message list, selection, unread counts, quick actions and
bulk operations.

```sh
ctest --test-dir build -R '^test_(MailBoxTreeView|MailboxNavigation|TagListWidget|FavoriteTagsModel|MessageRows|MsgListViewSelection|MsgListViewTeardown|MessageSelectionRestorer|SelectionAfterRemoval|UnreadFolders|RecentFolders|SpecialFolder|QuickFilters|PrettyMsgListFilters|GroupingMsgListModel|UnifiedMsgListModel|DestructiveActions|ViewStateStore|Imap_CopyAndFlagOperations|Imap_ViewStatePreservation|MainWindowAccounts_(goToFolderActionsWithoutFolders|checkMailAndNextUnreadFolder|destructiveActionsOffline|undoMoveFromTheKeyboard|quickActionsOffline|messageListFiltersOffline|powerUserProcessingOffline|folderViewStateOffline|unifiedInbox.*|unifiedSpamIsRestored)|MainWindowShell_sidebarShowsUnreadCounts)$'
```

Live: `live-imap-operations.sh` for Expunge, Empty Trash, Empty Junk and
Rename Folder; `live-imap-compose.sh` for list navigation and triage while
reading.

### M13.05: Reading, composition and attachments

Plan:
[04 Reading, composition and attachments](04-reading-composition-and-attachments.md).
The reader, the composer and its submission path, drafts and the outbox, and
attachments.

```sh
ctest --test-dir build -R '^test_(EnvelopeView|MessageView|ReaderActionBar|Html_formatting|rfccodecs|Rfc5322|MessageId|RelatedMessages|AttachmentPanel|AttachmentCollector|FileChooser|HeaderInputGuard|Composer_.*|Compose(AttachmentSources|IdentityMediator|SubmissionBridge)|SmtpClient|Sendmail|OutboxDialog|WebEngineMessageProfile|MainWindowAccounts_(composer.*|openMessageWindowFromTheMenu)|MainWindowShell_composerPointsOutCleanedHeaders)$'
```

Live: `live-imap-compose.sh` for reading, responses, compose, send and
recovery, Bcc and header safety, and attachments from files, other
applications and remote places; `live-imap-panels.sh` for the attachments,
details and related-messages panels.

### M13.06: Search, sorting and automation

Plan: [05 Search, sorting and automation](05-search-sorting-and-automation.md).
Search and its index, saved searches, sorting and grouping by relevance,
threading, mailing lists and mail rules.

```sh
ctest --test-dir build -R '^test_(Search.*|SavedSearch.*|SavedFilesSearchDialog|FileSearch|RelatedSearch|Relevance|Imap_Threading|MailingLists|MailRules|MailAutomation|AutomationSettings|RulesDialog|MainWindowAccounts_(savedSearches.*|findSavedFilesOpensTheDialog|groupingAndRelevanceOffline)|MainWindowShell_mailAutomationFollowsTheWindow)$'
```

Live: `live-imap-search.sh`; `live-imap-compose.sh` for rules on new mail.

### M13.07: Security and privacy

Plan: [06 Security and privacy](06-security-and-privacy.md). Signing and
encryption, link and remote-content safety, ClamAV, certificates, passwords,
private files and the external-services register.

```sh
ctest --test-dir build -R '^test_(Cryptography_.*|MessageSecurity|LinkSafety|LinkTarget|MailSafety|MailSafetyPrompt|ClamdScanner|TrustedCertificates|ClearTextPassword|PasswordBackend|PrivateFiles|ExternalExposure.*)$'
```

Live: `live-clamd.sh` scans through a real clamd with a one-line test
signature, so it says nothing about detecting real malware. The desktop
scenarios check that remote content in hostile mail stays blocked.

`test_Cryptography_PGP` is excluded in the container, where GpgME reports two
decryptions as failed, as recorded in the
[release gate](../quality/release-gate.md); it is
[residual risk](../CAVEATS.md#release-gate-scope) until it runs elsewhere.

### M13.08: Settings and notifications

Plan: [07 Settings and notifications](07-settings-and-notifications.md).
Settings and their schema, appearance and themes, new-mail notifications, the
activity log and inline notices.

```sh
ctest --test-dir build -R '^test_(SettingsDialog|SettingsSaving|SettingsSchema|SettingsSearch|SettingsStore|SettingsReference|ApplicationProfile|Appearance|Theme|Color|NewMail|NewMailWatcher|NotificationsDialog|ActivityLog|ActivityDialog|AccountNotices|InlineNotificationBar|OutputSurfaces|MainWindowShell_(failedFolderSyncStaysInTheActivityLog|protocolErrorStaysInTheActivityLog)|MainWindowAccounts_checkMailOfflineOffersToGoOnline)$'
```

Live: `live-imap-compose.sh`, slot `newMailRulesAndNotifications`, with a
recording notifier; the desktop scenarios with a fake notification server.

### M13.09: Desktop, services and assets

Plan: [08 Desktop, services and assets](08-desktop-services-and-assets.md).
D-Bus and Plasma integration, KRunner, the mail-status widget, background
running, session restore, icons and Nextcloud.

```sh
ctest --test-dir build -R '^test_(DesktopIntegration|DesktopFeedback|KRunnerBridge|MailStatus.*|PlasmaWidgetViews|PlasmaSearch|BackgroundRunning|ActivationToken|SessionRestart|ApplicationIconInstall|Nextcloud.*|Imap_MultiAccountUnread|MainWindowShell_(closingQuitsByDefault|closingHidesWhenRunningInBackground|requestsBringTheirWindowForward|sessionEndSavesUnsentMessages|taskManagerShowsTheUnreadCount))$'
```

Live: `live-nextcloud.sh`; `e2e-scenarios.sh` installs the app and drives it
through AT-SPI on Xvfb with a fake tray host and notification server, not a
Plasma session.

### M13.10: Calendar and contacts

Plan: [09 Calendar and contacts](09-calendar-and-contacts.md). The agenda and
contact panels.

```sh
ctest --test-dir build -R '^test_(Agenda.*|ContactPanelAddressBook)$'
```

Live: `live-imap-panels.sh` for the contact panel against live messages.

### M13.11: Notes, journal and workspaces

Plan: [10 Notes, journal and workspaces](10-notes-journal-and-workspaces.md).
Handing mail to notes, tasks and events.

```sh
ctest --test-dir build -R '^test_(MailToProductivity|MainWindowShell_mailToNotesNeedsANotesFolder)$'
```

Live: none. Handoffs to companion apps have only offscreen coverage.

[pass]: https://img.shields.io/badge/Pass-1a7f37
[known]: https://img.shields.io/badge/Known_failures-bc4c00
[excluded]: https://img.shields.io/badge/Excluded-6e7781
[not-run]: https://img.shields.io/badge/Not_run-6e7781
