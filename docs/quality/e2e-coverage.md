# End-to-end workflow coverage

**[Documentation hub](../README.md)** · **[Roadmap](../ROADMAP.md)** ·
**[Release readiness](../RELEASE.md)** · **[Pending tasks](../TODO.md)** ·
**[Caveats](../CAVEATS.md)** · **[Stabilization gate](stabilization-gate.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

This page is the [M11](../ROADMAP.md#m11-release-readiness-and-polish) map of
user workflows to the tests that drive them from start to finish
([#133](https://github.com/mikepadiernos/plasma-impresario/issues/133),
[#134](https://github.com/mikepadiernos/plasma-impresario/issues/134)). Each
row names the live test slots, the script that runs them and the offscreen
tests that cover the same code without a server. The
[desktop scenarios](#desktop-scenarios)
([#380](https://github.com/mikepadiernos/plasma-impresario/issues/380)) drive
the installed application from outside. Recorded on 2026-12-01.
The [workflow inventory](workflow-inventory.md) goes one level down, to each
menu item, shortcut, command-line option and D-Bus method that starts a
workflow, and the [acceptance map](../refinements/acceptance.md) groups every test
by refinement area with its latest result.

![Issues #133, #134 and #380: Merged](https://img.shields.io/badge/%23133_%23134_%23380-Merged-8250df)
![Desktop scenarios: 10 of 10 pass](https://img.shields.io/badge/Desktop_scenarios-10%2F10_pass-1a7f37)
![Plasma session: M14](https://img.shields.io/badge/Plasma_session-M14-6e7781)

Legend: ![Live][live] driven against a disposable server ·
![Offscreen tests][offscreen] covered by offscreen tests only ·
![Pass][pass] passes · ![Fixed][fixed] found and fixed ·
![Not covered][not-covered] needs a Plasma session or a real provider, see the
notes

> [!NOTE]
>
> The live tests run in the headless Linux development container against
> loopback-only servers with synthetic users, mail and files. The IMAP tests
> drive the real `MainWindow` with mouse clicks, key presses and the dialogs
> the application opens; the POP3, JMAP and Nextcloud tests drive the
> components behind those windows. All of them check the server's state, not
> only what is shown. They do not run in a Plasma session; see
> [what is not covered](#what-is-not-covered).

```mermaid
flowchart TD
    A[Offscreen tests: components without a server] --> B[Live test slots: MainWindow or components against a disposable server]
    B --> C[Desktop scenarios: installed app through AT-SPI on Xvfb]
    C --> D[M14: real Plasma session and real providers]
```

## Contents

- [Workflows](#workflows)
- [Live test slots](#live-test-slots)
  - [First start to a reply](#first-start-to-a-reply)
  - [New mail, rules and notifications](#new-mail-rules-and-notifications)
  - [Responses, reader extras and navigation](#responses-reader-extras-and-navigation)
- [Desktop scenarios](#desktop-scenarios)
  - [Scenarios](#scenarios)
  - [Running the scenarios](#running-the-scenarios)
  - [Screenshots](#screenshots)
  - [Found while running the scenarios](#found-while-running-the-scenarios)
- [How to run](#how-to-run)
- [What is not covered](#what-is-not-covered)

## Workflows

| Workflow                                  | Coverage                      | Live slots                                                                                                                                                                                                                                                           | Offscreen tests                                                                                                                                                                                  |
| ----------------------------------------- | ----------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| First start: account setup to a reply     | ![Live][live]                 | `test_LiveImapCompose::firstStartToReply`                                                                                                                                                                                                                            | `test_AccountSettingsDialog`, `test_AddAccountDialog`, `test_SettingsDialog`                                                                                                                     |
| Reading, triage and responses             | ![Live][live]                 | `test_LiveImapCompose::readingFlowToResponses`, `responsesFromTheWindow`, `readerExtrasAndNavigation`; `test_LiveImapOperations::destructiveActions`                                                                                                                 | `test_ReaderActionBar`, `test_DestructiveActions`, `test_Imap_CopyAndFlagOperations`                                                                                                             |
| Compose and send                          | ![Live][live]                 | `test_LiveImapCompose::composeSendAndRecover`, `bccAndHeaderSafety`                                                                                                                                                                                                  | `test_Composer_Submission`, `test_Composer_HeaderSafety`, `test_SmtpClient`, `test_Sendmail`                                                                                                     |
| Attachments                               | ![Live][live]                 | `test_LiveImapCompose::readingFlowToResponses`, `filesFromOtherApplications`, `remoteFiles`; `test_LiveImapPanels::panelsFollowLiveMessages`                                                                                                                         | `test_Composer_AttachmentRequests`, `test_AttachmentPanel`, `test_AttachmentCollector`                                                                                                           |
| Search                                    | ![Live][live]                 | The 11 slots of `test_LiveImapSearch`                                                                                                                                                                                                                                | `test_SearchQuery`, `test_SearchIndex`, `test_SearchResultsModel` and related                                                                                                                    |
| Mail rules on new mail                    | ![Live][live]                 | `test_LiveImapCompose::newMailRulesAndNotifications`                                                                                                                                                                                                                 | `test_MailRules`, `test_MailAutomation`, `test_RulesDialog`                                                                                                                                      |
| New-mail notifications                    | ![Live][live]                 | `test_LiveImapCompose::newMailRulesAndNotifications`, with a recording notifier                                                                                                                                                                                      | `test_NewMail`, `test_NewMailWatcher`, `test_NotificationsDialog`                                                                                                                                |
| Offline use and recovery                  | ![Live][live]                 | `test_LiveImap::authenticationFailureAndRecovery`, `test_LiveImapAccounts::sleepClosesTheConnectionAndWakingReconnects`, `test_LiveImapSearch::stopsSlowSearchesAndRetriesFailedPlaces`, `searchesIndexedMailOffline`; `test_LiveImapCompose::composeSendAndRecover` | `test_Imap_Offline`, `test_Imap_Reliability`, `test_Composer_Outbox`, `test_RetryBackoff`                                                                                                        |
| Several accounts                          | ![Live][live]                 | `test_LiveImapAccounts::accountsConnectAndSwitchIndependently`, `newProfilesKeepPasswordsOutOfSettings`, `repliesSendFromTheMessagesAccount`                                                                                                                         | `test_MainWindowAccounts`, `test_AccountRegistry`, `test_UnifiedMsgListModel`                                                                                                                    |
| Embedded panels                           | ![Live][live]                 | `test_LiveImapPanels::panelsFollowLiveMessages`                                                                                                                                                                                                                      | `test_EmbeddedPanels`, `test_AgendaPanel`, `test_ContactPanelAddressBook`                                                                                                                        |
| Large mailboxes                           | ![Live][live]                 | `test_LiveImapWorkloads::realWorldWorkloads`                                                                                                                                                                                                                         | `test_Imap_Workloads`                                                                                                                                                                            |
| POP3 accounts                             | ![Live][live]                 | The 5 slots of `test_LivePop3`                                                                                                                                                                                                                                       | `test_Pop3Fetch`, `test_LocalMailStore`                                                                                                                                                          |
| JMAP accounts                             | ![Live][live]                 | The 6 slots of `test_LiveJmap`                                                                                                                                                                                                                                       | `test_JmapSync`, `test_JmapSubmission`                                                                                                                                                           |
| Nextcloud files and share links           | ![Live][live]                 | The 11 slots of `test_LiveNextcloud`, through the Nextcloud components rather than the main window                                                                                                                                                                   | `test_NextcloudFiles`, `test_NextcloudClient`, `test_NextcloudDialogs`, `test_AttachmentPanel`, `test_MainWindowShell::composerAttachesFromNextcloud`, `composerConfirmsShareLinksBeforeSending` |
| Supported providers: discovery and OAuth  | ![Offscreen tests][offscreen] | None; needs provider accounts                                                                                                                                                                                                                                        | `test_ServerDiscovery`, `test_OAuth`, `test_AddAccountDialog`                                                                                                                                    |
| SMTP delivery                             | ![Offscreen tests][offscreen] | None; the live tests send through a local sendmail script                                                                                                                                                                                                            | `test_SmtpClient`, `test_Composer_Submission`                                                                                                                                                    |
| Desktop notifications, KWallet and Plasma | ![Not covered][not-covered]   | None; the `tray` and `notifications` [desktop scenarios](#scenarios) use stand-ins                                                                                                                                                                                   | `test_DesktopFeedback`, `test_PasswordBackend`                                                                                                                                                   |

## Live test slots

| Test                      | Script                                        | Slots                                                                                                                                                                                                                                                                                                                                                                             |
| ------------------------- | --------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `test_LiveImap`           | None; set `PLASMA_TEST_IMAPS_PORT`            | `authenticationFailureAndRecovery`; see [live verification](../TODO.md#live-verification-environment)                                                                                                                                                                                                                                                                             |
| `test_LiveImapAccounts`   | `tools/dev-container/live-imap-accounts.sh`   | `accountsConnectAndSwitchIndependently`, `newProfilesKeepPasswordsOutOfSettings`, `sleepClosesTheConnectionAndWakingReconnects`, `repliesSendFromTheMessagesAccount`                                                                                                                                                                                                              |
| `test_LiveImapCompose`    | `tools/dev-container/live-imap-compose.sh`    | `readingFlowToResponses`, `composeSendAndRecover`, `bccAndHeaderSafety`, `filesFromOtherApplications`, `remoteFiles`, `firstStartToReply`, `newMailRulesAndNotifications`, `responsesFromTheWindow`, `readerExtrasAndNavigation`                                                                                                                                                  |
| `test_LiveImapOperations` | `tools/dev-container/live-imap-operations.sh` | `destructiveActions`: Expunge, Empty Trash, Empty Junk and Rename Folder                                                                                                                                                                                                                                                                                                          |
| `test_LiveImapPanels`     | `tools/dev-container/live-imap-panels.sh`     | `panelsFollowLiveMessages`                                                                                                                                                                                                                                                                                                                                                        |
| `test_LiveImapSearch`     | `tools/dev-container/live-imap-search.sh`     | `searchesAcrossFoldersAndAccounts`, `stopsSlowSearchesAndRetriesFailedPlaces`, `explainsSearchesTheServerCannotRun`, `searchesWithQuerySyntax`, `searchesIndexedMailOffline`, `continuesIndexedSearchOnServer`, `opensMessagesByMessageId`, `showsMailingLists`, `clearsSearchAndFiltersInOneStep`, `showsSavedSearchesAsVirtualFolders`, `listsResultsInTheSearchResultsPanel`   |
| `test_LiveImapWorkloads`  | `tools/dev-container/live-imap-workloads.sh`  | `realWorldWorkloads`; see [performance](performance.md)                                                                                                                                                                                                                                                                                                                           |
| `test_LivePop3`           | `tools/dev-container/live-pop3.sh`            | `rejectsAnUntrustedCertificate`, `downloadsOverTlsOnce`, `downloadsOverStartTls`, `removesMailAfterDownload`, `reportsAWrongPassword`                                                                                                                                                                                                                                             |
| `test_LiveJmap`           | `tools/dev-container/live-jmap.sh`            | `downloadsServerMailIntoSpecialFolders`, `localChangesReachTheServer`, `serverChangesComeDownIncrementally`, `sendsThroughSubmission`, `localRemovalReachesTheServer`, `reportsAWrongPassword`                                                                                                                                                                                    |
| `test_LiveNextcloud`      | `tools/dev-container/live-nextcloud.sh`       | `signsInWithAnAppPassword`, `listsFoldersWithTheirPermissions`, `savesAttachmentsWithoutReplacingFiles`, `fetchesWhatOthersSharedWithTheUser`, `savesAttachmentsOfLocalAccountMessages`, `refusesSavingIntoReadOnlyShares`, `reportsAFullStorage`, `reportsMissingFiles`, `findsExistingLinkSharesOnly`, `unreachableServersFailWithoutWaitingLong`, `refusesARevokedAppPassword` |
| `test_ClamdScanner`       | `tools/dev-container/live-clamd.sh`           | `liveClamd`, scanning through a real `clamd`                                                                                                                                                                                                                                                                                                                                      |

### First start to a reply

`firstStartToReply` starts with an empty profile. It fills in the account
settings that open on the first start: an identity added through its own
dialog, the IMAP server and password, and a sendmail command with a copy kept
in Sent. It opens "Lunch on Friday" by mouse and checks that the server marks
it read. It flags the message with `S`, archives "Weekly news" with `A`, and
replies with `Ctrl+Shift+A`. The checks cover the reply's sender, recipient,
`In-Reply-To` header and quoted text, the answered flag on the server, and the
copy in Sent.

### New mail, rules and notifications

`newMailRulesAndNotifications` delivers three messages into the server's
Maildir while the window runs:

- A reviewed rule archives "Invoice 42".
- A rule flags the message from Alice.
- A rule that would delete "Receipt for your order" was never previewed, so it
  only records a "waits for a preview" entry in the activity log and leaves the
  message in place.

The recording notifier then receives one notification for the two messages
left in the INBOX. The archived invoice is not announced.

### Responses, reader extras and navigation

`responsesFromTheWindow` starts each response from the window's actions and
sends it through the sendmail stand-in:

- **Reply to All** keeps every address, and **Reply by Guess** replies to all
  but the user, or to the list on a message with a `List-Post` header.
- **Reply to Mailing List** goes to the `List-Post` address only.
- **Edit Draft…** reopens a draft file chosen in the file dialog and removes it
  once sent.
- **Resend…** passes the message on unchanged with `Resent-` headers.

`readerExtrasAndNavigation` opens the source, headers and standalone window of
a message, saves it as a file, and moves through the list with the next,
previous and unread actions. It checks the read state on the server after
**Mark as Read and Go to Next Unread** and **Mark as Unread**, copies and moves
messages through the folder pickers, goes to another folder and back to the
INBOX, focuses the quick search, and steps back through the one-at-a-time
layout.

## Desktop scenarios

The live slots above drive `MainWindow` from inside a test. The desktop
scenarios drive the installed application from outside, as a person and a
screen reader would
([#380](https://github.com/mikepadiernos/plasma-impresario/issues/380)):
`tools/e2e/scenarios.py` finds controls through AT-SPI, clicks and types with
`xdotool`, and checks the server's Maildir, the sendmail stand-in and the
desktop services. Each scenario leaves screenshots and a line in
`build-e2e/report.md` and `report.tsv`; a failing one also leaves a dump of the
accessible tree.

> [!NOTE]
>
> The scenarios run on Xvfb with Openbox and plain Qt, not in a Plasma session.
> `tools/e2e/desktop_mocks.py` stands in for Plasma's notification server and
> tray host and records what the application sends them. The screenshots show
> Qt's Fusion style, not Breeze. The renderer sandbox is off, because the
> container has no user namespaces.

### Scenarios

Recorded on 2026-12-01: 10 of 10 pass.

| Scenario        | What it does                                                                                                                                                                                                    | Status        |
| --------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------- |
| `setup`         | Starts with an empty profile; fills an identity and the IMAP and SMTP pages from the keyboard, accepts the new certificate, and opens INBOX                                                                     | ![Pass][pass] |
| `reading`       | Opens a message with two attachments; checks the attachments panel and the reader's attachment button                                                                                                           | ![Pass][pass] |
| `hostile`       | Opens HTML mail with a remote image and a misleading link; checks that remote content is blocked and **Load Remote Content** is offered                                                                         | ![Pass][pass] |
| `search`        | Narrows INBOX with the quick search and clears it again                                                                                                                                                         | ![Pass][pass] |
| `delete-undo`   | Moves a message to Trash from the reader and restores it with **Undo**                                                                                                                                          | ![Pass][pass] |
| `compose`       | Writes a message from <kbd>Ctrl</kbd>+<kbd>N</kbd> and sends it; checks the sendmail stand-in and the copy in Sent                                                                                              | ![Pass][pass] |
| `tray`          | Checks that the tray icon registers, its tooltip shows the unread count, and activating it hides and shows the window                                                                                           | ![Pass][pass] |
| `notifications` | Delivers mail while the window is hidden and checks the desktop notification                                                                                                                                    | ![Pass][pass] |
| `integrations`  | Hands a file over with `--attach` and a `mailto:`, opens a message with `--message-id` after **Search Servers**, and reviews a `--nextcloud-share` link from an unknown server before inserting it into a draft | ![Pass][pass] |
| `restart`       | Quits with <kbd>Ctrl</kbd>+<kbd>Q</kbd>, starts again and checks that the last folder reopens                                                                                                                   | ![Pass][pass] |

### Running the scenarios

Build first, then run every scenario, or a comma-separated list of them:

```sh
tools/dev-container/run.sh sh tools/dev-container/e2e-scenarios.sh build
tools/dev-container/run.sh sh tools/dev-container/e2e-scenarios.sh build reading,compose
```

The script installs the build into the throwaway container, seeds a synthetic
Dovecot with invented `example.test` mail, prepares a profile, and starts Xvfb,
Openbox, the session and accessibility buses and the stand-ins. Every scenario
except `setup` starts from that profile. Output goes to `build-e2e/`, or to
`PLASMA_E2E_OUT`.

### Screenshots

Taken by the scenarios from invented mail; plain Qt, not Plasma.

| Reading with the attachments panel                        | Remote content blocked                                                        |
| --------------------------------------------------------- | ----------------------------------------------------------------------------- |
| ![Reading a message](../screenshots/scenario-reading.png) | ![Remote content blocked](../screenshots/scenario-remote-content-blocked.png) |
| **Quick search**                                          | **Composer**                                                                  |
| ![Quick search](../screenshots/scenario-search.png)       | ![Composer](../screenshots/scenario-composer.png)                             |

### Found while running the scenarios

- ![Fixed][fixed] **The English tray tooltip ran together.** The English
  catalog dropped the separator, so the tooltip read "Plasma Impresario4
  unread messages". Fixed in `poqm/en`; the `tray` scenario checks for it.
- ![Fixed][fixed] **Server keywords showed as tags.** Dovecot's attachment
  detection sets `$HasAttachment` and `$HasNoAttachment`, and the reader
  listed them as removable tags. They are now treated like the other server
  keywords: hidden from the tags and refused as new tags. Covered by
  `test_TagListWidget`.
- ![Not covered][not-covered] **The reader overflows sideways.** It shows a
  horizontal scroll bar and clips the right end of the header at both window
  sizes used. Recorded in [edge cases](../EDGE.md#interface-and-embedded-panels)
  to check with Breeze in a Plasma session.
- ![Not covered][not-covered] **The window returns to its earlier size** when
  the first message opens after a resize, under Xvfb and Openbox. The runner
  resizes it again; recorded in
  [edge cases](../EDGE.md#interface-and-embedded-panels) to check in a Plasma
  session.

## How to run

Each script starts its own throwaway server and deletes it on exit. The IMAP,
POP3 and clamd scripts run inside the
[development container](../../CONTRIBUTING.md):

```sh
tools/dev-container/run.sh sh tools/dev-container/live-imap-compose.sh
```

The [stabilization gate](stabilization-gate.md) runs the six IMAP scripts and
the POP3 script together; it does not run the JMAP, Nextcloud or clamd
scripts.

`live-jmap.sh` and `live-nextcloud.sh` start Stalwart and Nextcloud in
separate containers with `docker`, so they run on the host, outside the
development container, after `test_LiveJmap` or `test_LiveNextcloud` is built.
Each then runs its test in the development container, sharing the server's
loopback interface:

```sh
sh tools/dev-container/live-nextcloud.sh build
```

| Script              | Server image                       | Override          |
| ------------------- | ---------------------------------- | ----------------- |
| `live-jmap.sh`      | `stalwartlabs/mail-server:v0.11.8` | `STALWART_IMAGE`  |
| `live-nextcloud.sh` | `nextcloud:34.0.6-apache`          | `NEXTCLOUD_IMAGE` |

`live-nextcloud.sh` starts Nextcloud 34 with SQLite, creates the users `work`
and `other` with a 3 MB quota for `work`, their files and shares, and two app
passwords, then deletes the server when the test ends.

`live-clamd.sh` loads only a one-line test signature, so it says nothing about
detecting real malware.

## What is not covered

- ![Not covered][not-covered] Real providers. Server discovery, OAuth sign-in
  and provider quirks are tested offscreen only; checks with real accounts wait
  for the
  [M14 Plasma session verification](../TODO.md#m14-real-plasma-session-verification).
  See the [provider setup caveat](../CAVEATS.md#provider-setup-and-gmail)
  ([#473](https://github.com/mikepadiernos/plasma-impresario/issues/473)).
- ![Not covered][not-covered] Hosted Nextcloud providers and the KDE Online
  Accounts backend. The live test uses a disposable Nextcloud 34 server and
  accounts connected with app passwords; see the
  [Nextcloud files and share links caveat](../CAVEATS.md#nextcloud-files-and-share-links)
  ([#515](https://github.com/mikepadiernos/plasma-impresario/issues/515)).
- ![Not covered][not-covered] SMTP delivery. The live tests send through a
  local sendmail script; see the
  [composing and sending caveat](../CAVEATS.md#composing-and-sending)
  ([#450](https://github.com/mikepadiernos/plasma-impresario/issues/450)).
- ![Not covered][not-covered] Plasma's notification server, tray and KWallet.
  The live test replaces desktop notifications with a recording notifier, the
  desktop scenarios use stand-ins on the session bus, and the container has no
  Secret Service. All three need a Plasma session.
- ![Not covered][not-covered] The **Review Rule…** button in the notification
  bar. The test checks the activity entry that the button opens, but does not
  click the button.
- ![Not covered][not-covered] Screen reader output. The desktop scenarios find
  controls through AT-SPI but do not run Orca; see the
  [accessibility audit](accessibility.md#what-the-audit-does-not-cover).

[fixed]: https://img.shields.io/badge/Fixed-1a7f37
[live]: https://img.shields.io/badge/Live-1a7f37
[not-covered]: https://img.shields.io/badge/Not_covered-6e7781
[offscreen]: https://img.shields.io/badge/Offscreen_tests-0969da
[pass]: https://img.shields.io/badge/Pass-1a7f37
