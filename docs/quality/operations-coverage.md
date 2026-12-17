# Mail operation outcomes

**[Documentation hub](../README.md)** · **[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Cross-product quality](../refinements/00-cross-product-quality.md)** ·
**[Acceptance map](../refinements/acceptance.md)** ·
**[End-to-end coverage](e2e-coverage.md)** · **[Edge cases](../EDGE.md#mail-operations)**

This page records how the mail operations that change data are tested when
they succeed, are cancelled, partly fail, fail, recover and persist
([#146](https://github.com/mikepadiernos/plasma-impresario/issues/146)). The
[end-to-end coverage](e2e-coverage.md) page follows whole workflows; this page
asks, for each operation, what happens to the mail when something goes wrong.
Recorded on 2026-11-30.

![Issue #146: Review][badge-issue]
![Isolation: checked][badge-isolation]
![Plasma session: M14][badge-session]

Legend: ![Covered][covered] an offscreen or live test checks this outcome ·
![Model][model] checked below the window only, not through the window's own
choice · ![Gap][gap] no test yet, ranked in [Gaps](#gaps) · ![None][none] the
operation has no such outcome

> [!IMPORTANT]
>
> Every test here uses isolated test data and synthetic credentials: fake
> servers inside the test, or disposable Dovecot, Postfix, Stalwart and POP3
> servers in the development container. The
> [isolation check](#isolation) confirms that no test writes into the home
> folder or connects to a real server.

## Contents

- [Outcomes](#outcomes)
- [Matrix](#matrix)
- [Tests by operation](#tests-by-operation)
- [Fixed while testing](#fixed-while-testing)
- [Isolation](#isolation)
- [Gaps](#gaps)
- [How to run](#how-to-run)

## Outcomes

| Outcome         | The test checks that                                                                 |
| --------------- | ------------------------------------------------------------------------------------ |
| Success         | The operation does what was asked, on the server or on disk                          |
| Cancellation    | Stopping it, or declining its question, leaves everything as it was                  |
| Partial failure | When one step fails after another succeeded, no mail is lost and the user is told    |
| Failure         | A refused or interrupted operation is reported once and leaves the mail where it was |
| Recovery        | Retrying, reconnecting or restarting finishes the work without doing any of it twice |
| Persistence     | What the user sees afterwards is what the server or disk keeps, also after a restart |

## Matrix

| Operation                     | Success             | Cancellation        | Partial failure     | Failure             | Recovery            | Persistence         |
| ----------------------------- | ------------------- | ------------------- | ------------------- | ------------------- | ------------------- | ------------------- |
| Move and Delete to Trash      | ![Covered][covered] | ![None][none]       | ![Covered][covered] | ![Covered][covered] | ![Model][model]     | ![Covered][covered] |
| Undo a move                   | ![Covered][covered] | ![None][none]       | ![Gap][gap]         | ![Gap][gap]         | ![Gap][gap]         | ![Covered][covered] |
| Copy                          | ![Covered][covered] | ![None][none]       | ![None][none]       | ![Covered][covered] | ![Gap][gap]         | ![Gap][gap]         |
| Flags, read state and junk    | ![Covered][covered] | ![None][none]       | ![Gap][gap]         | ![Covered][covered] | ![Gap][gap]         | ![Covered][covered] |
| Delete Permanently, Expunge   | ![Covered][covered] | ![Covered][covered] | ![Covered][covered] | ![Covered][covered] | ![Covered][covered] | ![Covered][covered] |
| Empty Trash and Junk          | ![Covered][covered] | ![Gap][gap]         | ![None][none]       | ![Covered][covered] | ![Gap][gap]         | ![Covered][covered] |
| Create, rename, delete folder | ![Covered][covered] | ![Gap][gap]         | ![Covered][covered] | ![Covered][covered] | ![Gap][gap]         | ![Covered][covered] |
| Send over SMTP or sendmail    | ![Covered][covered] | ![Covered][covered] | ![Covered][covered] | ![Covered][covered] | ![Covered][covered] | ![Covered][covered] |
| File the copy in Sent         | ![Covered][covered] | ![None][none]       | ![Covered][covered] | ![Covered][covered] | ![Covered][covered] | ![Covered][covered] |
| Close, save or discard drafts | ![Covered][covered] | ![Covered][covered] | ![None][none]       | ![Gap][gap]         | ![Covered][covered] | ![Covered][covered] |
| Save an attachment            | ![Covered][covered] | ![Covered][covered] | ![None][none]       | ![Covered][covered] | ![Gap][gap]         | ![Covered][covered] |
| POP3 download                 | ![Covered][covered] | ![Covered][covered] | ![Covered][covered] | ![Covered][covered] | ![Covered][covered] | ![Covered][covered] |
| JMAP sync and submission      | ![Covered][covered] | ![Gap][gap]         | ![Gap][gap]         | ![Covered][covered] | ![Covered][covered] | ![Covered][covered] |
| Mail rules on new mail        | ![Covered][covered] | ![None][none]       | ![Covered][covered] | ![Covered][covered] | ![Gap][gap]         | ![Covered][covered] |
| Window and session state      | ![Covered][covered] | ![None][none]       | ![None][none]       | ![None][none]       | ![Gap][gap]         | ![Covered][covered] |

## Tests by operation

Offscreen tests are named as `test_Name::slot`; live tests run against the
disposable servers of the [live scripts](e2e-coverage.md#live-test-slots).

### Move and Delete to Trash

- **Success:** `test_Imap_CopyAndFlagOperations::testMoveRfc3501`,
  `testMoveUidPlus`, `testMoveRfcMove`, `testMoveByUid`; live
  `test_LiveImapOperations::destructiveActions` moves to Trash and Junk.
- **Partial failure:** `test_Imap_Reliability::testRefusedDeleteAfterCopyKeepsEveryMessage`.
  The copy succeeds but the server refuses to mark the originals deleted; the
  move fails once with a message naming the destination, and every original
  keeps its flags.
- **Failure:** `test_Imap_Reliability::testRefusedMoveKeepsTheMessage`,
  `testLostConnectionDuringMoveKeepsTheMessage`.
- **Recovery:** `test_Imap_Reliability::testMoveCompletesAfterReconnecting`;
  after a partial failure, Retry only removes the originals, so nothing is
  copied twice. The window chooses that retry from
  `CopyMoveMessagesTask::copiedWithoutRemoving()`; the test checks the task and
  the retried STORE, not the notification's button.
- **Persistence:** the reliability tests read the flags back from the cache;
  the live test checks the folders on the server.

### Undo a move

- **Success and persistence:** live `test_LiveImapOperations::destructiveActions`
  moves a message to Trash and back with Undo, then checks the server.
- **Gaps:** an Undo the server refuses, an Undo after the source folder was
  renamed, and an Undo interrupted by a lost connection.

### Copy

- **Success:** `test_Imap_CopyAndFlagOperations::testCopyUidFromCopy`.
- **Failure:** `test_Imap_Reliability::testRefusedCopyKeepsTheMessage`.
- **Gaps:** retrying a failed copy and checking the destination on a live
  server.

### Flags, read state and junk

- **Success:** `test_Imap_CopyAndFlagOperations::testUpdateAllFlags`,
  `testMarkReadReportsCompletion`; live `destructiveActions` for Mark as Junk.
- **Failure:** `test_Imap_CopyAndFlagOperations::testMarkReadReportsFailure`,
  `test_Imap_Reliability::testLostConnectionDuringFlagChangeIsReported`.
- **Persistence:** flags shown before the server confirms them are rolled back
  when it refuses or the connection ends;
  `testRefusedDeleteAfterCopyKeepsEveryMessage` and
  `testLostConnectionDuringFlagChangeIsReported` read the cache afterwards.
- **Gaps:** a STORE that the server applies to only part of the messages, and
  retrying a failed flag change.

### Delete Permanently and Expunge

- **Success:** `test_Imap_CopyAndFlagOperations::testDeletePermanentlyUidPlus`,
  `testDeletePermanentlyWithoutUidPlus`; live `destructiveActions`.
- **Cancellation:** live `destructiveActions` declines Delete Permanently and
  Expunge once each, then checks that the server still has the message.
- **Partial failure and failure:**
  `test_Imap_CopyAndFlagOperations::testDeletePermanentlyExpungeRefused`. The
  messages are marked deleted, the server refuses EXPUNGE, the failure is
  reported and the messages stay listed with their confirmed mark.
- **Recovery:** after declining, the live test answers again and the
  operation completes once.

### Empty Trash and Junk

- **Success:** `test_Imap_CopyAndFlagOperations::testEmptyMailbox`; live
  `destructiveActions` empties both and checks that other folders keep their
  messages.
- **Failure:** `test_Imap_CopyAndFlagOperations::testEmptyMailboxFailure`.
- **Gaps:** declining the question, and emptying again after a failure.

### Create, rename and delete folders

- **Success:** `test_Imap_Tasks_CreateMailbox::testCreateOneMore`,
  `test_Imap_Tasks_RenameMailbox::testRename`, `testRenameNested`,
  `test_Imap_Tasks_DeleteMailbox::testDeleteOne`; live `destructiveActions`
  renames the open folder and keeps its messages.
- **Partial failure:** `test_Imap_Tasks_RenameMailbox::testRenameListFails`,
  where the rename succeeds but listing the new name does not.
- **Failure:** `testCreateFail`, `testRenameFail`, `testRenameOffline`,
  `testDeleteFail`, `testDeleteCurrentQresyncDeleteNo`.
- **Gaps:** cancelling the folder name dialog, and renaming again after an
  offline refusal.

### Send over SMTP or sendmail

- **Success:** `test_SmtpClient::deliveryReportsSentOnce`,
  `test_Sendmail::deliveryReportsSentOnce`; live
  `test_LiveImapCompose::composeSendAndRecover`, `firstStartToReply`.
- **Cancellation:** `test_SmtpClient::cancellingDuringCertificateCheckReportsOneError`.
- **Partial failure:** `test_SmtpClient::refusedRecipientSendsNothing`. When
  one recipient is refused, nobody receives the message and the server's reason
  is reported.
- **Failure:** `connectionRefusedReportsOneError`,
  `droppedConnectionReportsOneError`, `failedTlsHandshakeReportsOneError`,
  `rejectedCertificateReportsOneError`;
  `test_Sendmail::refusalBeforeReadingReportsOneError`, `successWithoutReadingIsNotSent`,
  `crashReportsOneError`, `missingCommandReportsOneError`;
  `test_Composer_Outbox::testRefusedBecomesDraftWithReason`,
  `testRefusedWithoutDraftKeepsTheMessage`.
- **Recovery:** `test_Composer_Outbox::testTransientFailureRetriesWithBackoff`,
  `testInterruptedWaitsForTheUser`, `testMissingPasswordRetriesLater`,
  `testOfflineWaitsUntilWoken`; `test_OutboxDialog::interruptedMessageAsksBeforeSendingAgain`.
- **Persistence:** `test_Composer_Outbox::testPersistsAcrossRestart`;
  `test_MainWindowAccounts::composerQueuesOfflineMessageInOutbox` queues a
  message while offline and finds it after a restart.

### File the copy in Sent

- **Success:** `test_Composer_Outbox::testSendsThenFiles`.
- **Partial failure and failure:** `testFilingFailureNeverSendsAgain`, where
  the message was sent but could not be filed.
- **Recovery and persistence:** `testRestartWhileFilingOnlyFiles`.

### Close, save or discard drafts

- **Success, cancellation and recovery:** live
  `test_LiveImapCompose::composeSendAndRecover`. Cancel on the close question,
  and closing the file dialog after Save, both keep the composer open; a
  message left open when the application ends unexpectedly opens again at the
  next start.
- **Persistence:** `test_Composer_Outbox::testMoveToDrafts`,
  `test_OutboxDialog::refusedMessageMovesToDrafts`.
- **Gap:** a draft that cannot be written, for example on a full disk.

### Save an attachment

- **Success, cancellation and failure:** `test_Imap_BodyParts::testDownloadOffline`
  saves a part that arrives later, then checks that a closed file dialog saves
  nothing and that a missing folder or a name taken by a folder is reported.
- **Gap:** saving again after a failure.

### POP3 download

- **Success:** `test_Pop3Fetch::downloadsAndUnstuffs`, `signsInWithAuthPlain`;
  live `test_LivePop3::downloadsOverTlsOnce`, `downloadsOverStartTls`.
- **Cancellation:** `test_Pop3Fetch::keepsMailWhenCancelled`. Cancelling during
  a download keeps every message on the server.
- **Partial failure:** `keepsMailWhenTheConnectionDrops`.
- **Failure:** `reportsWrongPassword`, `reportsBusyMailbox`, `timesOut`,
  `refusesToSignInWithoutStls`, `failsWithoutUidlOrTop`.
- **Recovery:** `downloadsOnlyNewMail`, `identifiesMailWithoutUidl`.
- **Persistence:** `removesMailAfterDownload`, `keepsRecentMailForDays`; live
  `test_LivePop3::removesMailAfterDownload`.

### JMAP sync and submission

- **Success:** `test_JmapSync::firstVisitDownloadsFoldersAndMessages`,
  `sendsLocalChangesToTheServer`, `receivesServerChanges`,
  `managesFoldersOnTheServer`; `test_JmapSubmission::sendsAndKeepsTheMessageInSent`;
  live `test_LiveJmap` against Stalwart.
- **Failure:** `test_JmapSync::reportsWhatWentWrong`;
  `test_JmapSubmission::refusedMessagesLeaveNoCopy`, `wrongPasswordsAreReported`.
- **Recovery:** `test_JmapSync::comparesEverythingWhenChangesAreUnknown`;
  `test_JmapSubmission::asksForTheMissingPassword`.
- **Persistence:** `test_JmapSubmission::keepsTheMessageInDraftsWithoutSent`;
  live `localChangesReachTheServer`, `localRemovalReachesTheServer`.
- **Gaps:** cancelling a sync, and a batch the server applies only in part.

### Mail rules on new mail

- **Success:** `test_MailAutomation::rulesMarkNewMailAndItIsAnnounced`,
  `movingRulesWaitForAPreview`; live
  `test_LiveImapCompose::newMailRulesAndNotifications`.
- **Partial failure and failure:** `test_MailAutomation::refusedRuleActionsAreReported`.
  A refused flag and a move whose removal is refused are both recorded in the
  activity log with the server's reason, with a way to the rule's settings.
- **Gap:** rules that were running when the connection was lost.

### Window and session state

- **Success and persistence:** `test_SessionRestart::persistsAfterExit`,
  `test_MainWindowAccounts::unifiedInboxIsRestored`, `unifiedSpamIsRestored`.
- **Gap:** window, folder and selection state after the application ends
  unexpectedly. Unsent messages are covered under
  [drafts](#close-save-or-discard-drafts).

## Fixed while testing

- **A refused removal could lose track of a move.** A move by COPY and STORE
  `\Deleted` reported completion as soon as the copy succeeded. If the server
  then refused the STORE, the originals were shown as deleted while the server
  kept them, and Retry would have copied them a second time.
  `CopyMoveMessagesTask` now waits for the STORE, reports the refusal, and the
  window's Retry only removes the originals. `UpdateFlagsTask` rolls back flags
  shown before the server's answer when the server refuses them or the
  connection ends.
- **A refusal by sendmail was reported twice.** A sendmail command which
  refused a message before reading it caused both a write error and its exit
  status to be reported, so the composer showed two errors and could lose the
  command's reason. A crash was also reported twice, and a command which ended
  successfully without taking the message counted as sent. Each message now
  ends in exactly one result. This was the cause of the intermittent
  `test_LiveImapCompose` failures: 10 of 10 runs passed afterwards.
- **Replying just before the window closed could crash.** The reader answers a
  pending quote while the window deletes its children, and the reply used a
  message index whose model was already gone. The window now ignores such
  answers while it closes; live `readingFlowToResponses` ends with that reply.
- **Two test slots never ran.** `test_MainWindowAccounts::unifiedSpamIsRestored`
  and `composerQueuesOfflineMessageInOutbox` existed but had no ctest entry;
  both now run in the suite and in the [acceptance map](../refinements/acceptance.md).
- **One test wrote into the home folder.** `test_PlasmaWidgetViews` let QML
  write its compiled cache into `~/.cache`; it now runs with
  `QML_DISABLE_DISK_CACHE=1`.

## Isolation

`tools/check-test-isolation.py` runs ctest with `HOME` pointing at an empty
folder and a small `connect()` logger preloaded into every test process. It
fails when a test writes a file outside Qt's test-mode folder `~/.qttest`, or
opens a TCP connection to anything but the loopback interface. UDP connections
are listed but allowed: connecting a UDP socket sends nothing, and Chromium
uses one to find its route.

Result on 2026-11-30, in the development container with
`-j4 -E Cryptography_PGP`:

| Check                     | Result                                                             |
| ------------------------- | ------------------------------------------------------------------ |
| Files outside `~/.qttest` | 0                                                                  |
| External TCP connections  | 0                                                                  |
| Loopback endpoints        | 115                                                                |
| External UDP connections  | 1, from `test_WebEngineMessageProfile`; sends nothing              |
| Tests run                 | 264; the 3 failures are the open bugs listed in the acceptance map |

Before the `test_PlasmaWidgetViews` fix, the same check failed on the QML
cache. It needs Linux and a C compiler, so it runs only in the development
container.

## Gaps

Ranked by the risk of losing or duplicating mail, then by how often the path
is used:

| Rank | Gap                                                                       | Risk                                        |
| ---- | ------------------------------------------------------------------------- | ------------------------------------------- |
| 1    | A draft that cannot be written                                            | An unsent message could be lost             |
| 2    | Undo refused, interrupted, or after the source folder was renamed         | Messages could stay in Trash without notice |
| 3    | A STORE applied to part of a selection, and retrying flag changes         | Shown flags could differ from the server    |
| 4    | Window, folder and selection state after an unexpected end                | The user loses their place                  |
| 5    | Retrying a failed copy                                                    | A copy could be made twice                  |
| 6    | Rules running when the connection is lost                                 | A rule could act twice or not at all        |
| 7    | Cancelling a JMAP sync, and partial JMAP batches                          | Local and server state could differ         |
| 8    | Cancelling OpenPGP, and S/MIME signing and encryption failures            | A message could be sent unprotected         |
| 9    | Cancelling the folder name dialog, and renaming again after going offline | Low; the folder keeps its name              |

Two limits of the tests themselves:

- The window's choice between retrying a whole move and only removing the
  originals is checked through the task, not by pressing Retry in the
  notification.
- `test_LiveImap` has no live script, so its sign-in failure and recovery slot
  is not run; see the [acceptance map](../refinements/acceptance.md#latest-results).

## How to run

```sh
QT_QPA_PLATFORM=offscreen ctest --test-dir build -R '^test_(Imap_Reliability|Imap_CopyAndFlagOperations|Imap_Tasks_.*Mailbox|Imap_BodyParts|SmtpClient|Sendmail|Composer_Outbox|OutboxDialog|Pop3Fetch|Jmap.*|MailAutomation|SessionRestart)$'
tools/dev-container/run.sh sh tools/dev-container/live-imap-operations.sh
tools/dev-container/run.sh sh tools/dev-container/live-imap-compose.sh
tools/dev-container/run.sh tools/check-test-isolation.py --build-dir build
```

[badge-isolation]: https://img.shields.io/badge/Isolation-checked-1a7f37
[badge-issue]: https://img.shields.io/badge/%23146-Review-2f81f7
[badge-session]: https://img.shields.io/badge/Plasma_session-M14-6e7781
[covered]: https://img.shields.io/badge/Covered-1a7f37
[gap]: https://img.shields.io/badge/Gap-bc4c00
[model]: https://img.shields.io/badge/Model-0969da
[none]: https://img.shields.io/badge/None-6e7781
