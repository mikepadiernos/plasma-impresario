# Reported bugs

**[Documentation](README.md)** · **[Roadmap](ROADMAP.md)** ·
**[Pending tasks](TODO.md)** · **[Caveats](CAVEATS.md)** ·
**[Edge cases](EDGE.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

This log is the source of truth for confirmed user-visible bugs and reliability
issues, both open and fixed. Each entry links its `[bug]` issue on the
[project board](https://github.com/users/mikepadiernos/projects/4).

[#579](https://github.com/mikepadiernos/plasma-impresario/issues/579) is Merged.
[#576](https://github.com/mikepadiernos/plasma-impresario/issues/576) is Merged.
As of 2026-12-02, the remaining statuses below matched their issue state and
board status.
[#567](https://github.com/mikepadiernos/plasma-impresario/issues/567) and
[#568](https://github.com/mikepadiernos/plasma-impresario/issues/568), found on
2026-12-02 in the full `test_MainWindowAccounts` run, are both merged.
[#539](https://github.com/mikepadiernos/plasma-impresario/issues/539) to
[#541](https://github.com/mikepadiernos/plasma-impresario/issues/541), found as
test failures on 2026-11-29, and
[#559](https://github.com/mikepadiernos/plasma-impresario/issues/559) and
[#561](https://github.com/mikepadiernos/plasma-impresario/issues/561), found on
2026-11-30, are merged.

**Legend:** status ![Open][open] · ![Fix in progress][fix-in-progress] ·
![Needs verification][needs-verification] fixed, not yet verified ·
![Fixed][fixed] fixed and Completed or Merged on the board; board
![Completed][completed] · ![Merged][merged]

> [!IMPORTANT]
>
> An issue is complete only when its project status is ![Completed][completed]
> or ![Merged][merged]. ![Completed][completed] does not necessarily mean merged
> into `main`.

## Status

| Status          | Issue                                                                 | Bug                                                                                 | Board             |
| --------------- | --------------------------------------------------------------------- | ----------------------------------------------------------------------------------- | ----------------- |
| ![Fixed][fixed] | [#579](https://github.com/mikepadiernos/plasma-impresario/issues/579) | Installer mixes Homebrew and system libraries during system Qt fallback             | ![Merged][merged] |
| ![Fixed][fixed] | [#576](https://github.com/mikepadiernos/plasma-impresario/issues/576) | Installer selects incomplete Homebrew Qt instead of installed system Qt             | ![Merged][merged] |
| ![Fixed][fixed] | [#568](https://github.com/mikepadiernos/plasma-impresario/issues/568) | oauthAccountsOfferSignIn times out in the full test_MainWindowAccounts run          | ![Merged][merged] |
| ![Fixed][fixed] | [#567](https://github.com/mikepadiernos/plasma-impresario/issues/567) | messageListFiltersOffline fails only after earlier tests in test_MainWindowAccounts | ![Merged][merged] |
| ![Fixed][fixed] | [#561](https://github.com/mikepadiernos/plasma-impresario/issues/561) | A request made while switching folders aborts the IMAP connection                   | ![Merged][merged] |
| ![Fixed][fixed] | [#559](https://github.com/mikepadiernos/plasma-impresario/issues/559) | Search index progress is not reported within a folder                               | ![Merged][merged] |
| ![Fixed][fixed] | [#542](https://github.com/mikepadiernos/plasma-impresario/issues/542) | Live compose check can inspect the wrong stored message                             | ![Merged][merged] |
| ![Fixed][fixed] | [#541](https://github.com/mikepadiernos/plasma-impresario/issues/541) | Icon install creates icon-theme.cache in a staged prefix without one                | ![Merged][merged] |
| ![Fixed][fixed] | [#540](https://github.com/mikepadiernos/plasma-impresario/issues/540) | Account switcher hidden in test_MainWindowAccounts focusFollowsScreenOrder          | ![Merged][merged] |
| ![Fixed][fixed] | [#539](https://github.com/mikepadiernos/plasma-impresario/issues/539) | Header backfill fetches unexpected UID ranges in test_Imap_HeaderBackfill           | ![Merged][merged] |
| ![Fixed][fixed] | [#532](https://github.com/mikepadiernos/plasma-impresario/issues/532) | Threading options are unavailable in some message list configurations               | ![Merged][merged] |
| ![Fixed][fixed] | [#446](https://github.com/mikepadiernos/plasma-impresario/issues/446) | Message list stays empty after going online again                                   | ![Merged][merged] |
| ![Fixed][fixed] | [#427](https://github.com/mikepadiernos/plasma-impresario/issues/427) | APPENDUID with several UIDs reads past the end of the response                      | ![Merged][merged] |
| ![Fixed][fixed] | [#426](https://github.com/mikepadiernos/plasma-impresario/issues/426) | Message list view can crash while being destroyed                                   | ![Merged][merged] |
| ![Fixed][fixed] | [#425](https://github.com/mikepadiernos/plasma-impresario/issues/425) | Threaded quick search sends search words unquoted                                   | ![Merged][merged] |
| ![Fixed][fixed] | [#376](https://github.com/mikepadiernos/plasma-impresario/issues/376) | Reply to All but Me keeps the user's address without an identity                    | ![Merged][merged] |
| ![Fixed][fixed] | [#366](https://github.com/mikepadiernos/plasma-impresario/issues/366) | An untrusted SMTP certificate cannot be accepted                                    | ![Merged][merged] |
| ![Fixed][fixed] | [#364](https://github.com/mikepadiernos/plasma-impresario/issues/364) | Sending hangs when the SMTP connection fails                                        | ![Merged][merged] |
| ![Fixed][fixed] | [#241](https://github.com/mikepadiernos/plasma-impresario/issues/241) | Plasma displays a generic icon instead of the application icon                      | ![Merged][merged] |
| ![Fixed][fixed] | [#228](https://github.com/mikepadiernos/plasma-impresario/issues/228) | Installed app missing from Plasma application menu                                  | ![Merged][merged] |

Limitations of implemented features are tracked in [caveats](CAVEATS.md), and
unconfirmed scenarios in [edge cases](EDGE.md).

> [!TIP]
>
> To report a new bug, add it here with the template below and create a matching
> issue titled `[bug] …` with the `bug` label on the project board. Link the
> issue from the entry.

## Open issues

No bugs are open.

## Fixed issues

### [bug] Installer mixes Homebrew and system libraries during system Qt fallback

| Field            | Details                                                                                                                                                                                              |
| ---------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Issue**        | [#579](https://github.com/mikepadiernos/plasma-impresario/issues/579)                                                                                                                                |
| **Status**       | ![Merged][merged]                                                                                                                                                                                    |
| **Reproduction** | On CachyOS with Homebrew on the search path, configure with the system Qt fallback and build the application.                                                                                        |
| **Expected**     | A system Qt fallback uses compatible distribution libraries.                                                                                                                                         |
| **Actual**       | The build mixes Homebrew and system libraries and fails to link against curl and FFmpeg symbols.                                                                                                     |
| **Cause**        | The fallback selected system Qt but did not prioritize the distribution prefix for other dependencies.                                                                                               |
| **Fix**          | Prioritize the distribution CMake prefix during the fallback. Existing mixed build caches need a fresh build tree. Merged in [PR #580](https://github.com/mikepadiernos/plasma-impresario/pull/580). |

### [bug] Installer selects incomplete Homebrew Qt instead of installed system Qt

| Field            | Details                                                                                                                                                                                                                    |
| ---------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Issue**        | [#576](https://github.com/mikepadiernos/plasma-impresario/issues/576)                                                                                                                                                      |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                          |
| **Reproduction** | On CachyOS with Homebrew Qt and system `qt6-5compat` installed, run `./install.sh --default`.                                                                                                                              |
| **Expected**     | CMake finds a complete Qt installation, or reports a missing dependency accurately.                                                                                                                                        |
| **Actual**       | CMake selects Homebrew Qt, which lacks Core5Compat, and suggests reinstalling the already installed system package.                                                                                                        |
| **Cause**        | The Homebrew Qt CMake configuration is selected before the distribution's Qt packages.                                                                                                                                     |
| **Fix**          | Retry with the distribution's Qt when the incomplete Homebrew selection and system packages are detected, preserving explicit overrides. Merged in [PR #577](https://github.com/mikepadiernos/plasma-impresario/pull/577). |

### [bug] oauthAccountsOfferSignIn times out in the full test_MainWindowAccounts run

| Field            | Details                                                                                                                                                                                                                                                                                                                                       |
| ---------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Issue**        | [#568](https://github.com/mikepadiernos/plasma-impresario/issues/568)                                                                                                                                                                                                                                                                         |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                                                                                                                                             |
| **Reproduction** | Build `test_MainWindowAccounts` without the optional QtKeychain plugin, then run `oauthAccountsOfferSignIn` alone in the dev container with `QT_QPA_PLATFORM=offscreen`.                                                                                                                                                                      |
| **Expected**     | `oauthAccountsOfferSignIn` passes whether or not the QtKeychain plugin is built, and the binary completes.                                                                                                                                                                                                                                    |
| **Actual**       | Alone, the test failed at `tests/Gui/test_MainWindowAccounts.cpp:3020` because `pluginManager()->password()` was null. The 300 s full-run timeout from the report did not reproduce on `main` in any configuration tested.                                                                                                                    |
| **Cause**        | The precondition assumed the optional shared QtKeychain plugin is built and loaded. Production code already handles a missing password plugin through the storage-unavailable failure. The `DB is locked` messages from accounts-glib are noise.                                                                                              |
| **Fix**          | The test waits for plugin loading (`pluginsChanged`) and derives the expected failure from the plugin actually present. Merged through [PR #573](https://github.com/mikepadiernos/plasma-impresario/pull/573) (merge commit `338b6d9c`). The full binary passes 35/35 with and without the QtKeychain plugin, and without `dbus-run-session`. |
| **Notes**        | Found 2026-12-02 in the same run as #567, which had its own root cause. The timeout is unverified: reopen #568 with a log if it returns.                                                                                                                                                                                                      |

### [bug] messageListFiltersOffline fails only after earlier tests in test_MainWindowAccounts

| Field            | Details                                                                                                                                                                                                                                                            |
| ---------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| **Issue**        | [#567](https://github.com/mikepadiernos/plasma-impresario/issues/567)                                                                                                                                                                                              |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                                                                  |
| **Reproduction** | Run the full `test_MainWindowAccounts` binary in the dev container with `QT_QPA_PLATFORM=offscreen`. Run `messageListFiltersOffline` after earlier tests in the binary.                                                                                            |
| **Expected**     | `messageListFiltersOffline` passes whether it runs alone or after earlier tests.                                                                                                                                                                                   |
| **Actual**       | In the full run it failed at `tests/Gui/test_MainWindowAccounts.cpp:1596` (`"3 selected"`); the status read `5 messages, 5 unread · 3 selected`.                                                                                                                   |
| **Cause**        | `checkMailAndNextUnreadFolder()` seeds INBOX, with 5 messages, into the shared `impresario-imap-cache` under `XDG_CACHE_HOME`. A later window restored INBOX as its current folder.                                                                                |
| **Fix**          | `MainWindowAccountsTest::cleanup()` removes the IMAP cache directory before each test. Merged through [PR #571](https://github.com/mikepadiernos/plasma-impresario/pull/571) (merge commit `0652fd7f`); `messageListFiltersOffline` passes in the full binary run. |
| **Notes**        | Found 2026-12-02 in the full run after the #540 fix. Separate from #568, which was fixed separately.                                                                                                                                                               |

### [bug] A request made while switching folders aborts the IMAP connection

| Field            | Details                                                                                                                                                                                                                                                                                                                                                                                                                         |
| ---------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Issue**        | [#561](https://github.com/mikepadiernos/plasma-impresario/issues/561)                                                                                                                                                                                                                                                                                                                                                           |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                                                                                                                                                                                                                               |
| **Reproduction** | Switch to another folder and, before the event loop runs, start a request which needs no folder, such as creating a folder. `test_LiveImapCompose` hit it intermittently in `newMailRulesAndNotifications` and `readerExtrasAndNavigation`.                                                                                                                                                                                     |
| **Expected**     | The request is sent, and the old folder is then left for the new one.                                                                                                                                                                                                                                                                                                                                                           |
| **Actual**       | `KeepMailboxOpenTask::addDependentTask()` queued `terminate()` when the replacement arrived with nothing pending. A request added before the queued call ran failed `Q_ASSERT(dependingTasksNoMailbox.isEmpty())` at `KeepMailboxOpenTask.cpp:319`; without assertions it was handed to a connection that never activated it.                                                                                                   |
| **Fix**          | The queued call is `terminateIfReady()`, which checks `isReadyToTerminate()` again; a task which arrived in the meantime runs, and `slotTaskDeleted()` terminates once it ends. `test_Imap_Tasks_KeepMailboxOpen::testRequestWhileReplacementIsQueued` creates a folder right after a switch; without the fix it fails the assertion every time. Fixed on `fix/keepmailbox-queued-terminate`, merged into `main` in `37ff1aa6`. |
| **Notes**        | Found on 2026-11-30 while adding live checks for [#143](https://github.com/mikepadiernos/plasma-impresario/issues/143), and fixed the same day.                                                                                                                                                                                                                                                                                 |

### [bug] Search index progress is not reported within a folder

| Field            | Details                                                                                                                                                                                                                                                                                                        |
| ---------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Issue**        | [#559](https://github.com/mikepadiernos/plasma-impresario/issues/559)                                                                                                                                                                                                                                          |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                                                                                                              |
| **Reproduction** | Run the suite in parallel in the dev container, for example `ctest -j4` or the release gate; `test_SearchIndex` failed intermittently and passed when run alone.                                                                                                                                               |
| **Expected**     | The indexer reports its progress after each batch, so the **Offline Search Index** dialog's message count advances through a folder, and `testProgress` passes under any load.                                                                                                                                 |
| **Actual**       | `SearchIndexer` emitted `progressChanged` only when a folder or pass ended, so the dialog's count stalled for a whole folder. `testProgress` polled for a position that lasts a single 50 ms batch and, under load, saw 0 at `tests/Misc/test_SearchIndex.cpp:765`.                                            |
| **Fix**          | `SearchIndexer::step()` emits `progressChanged` after each batch and starts the next one only while the pass runs. `testProgress` records every reported state and checks the INBOX positions; without the fix it fails every time. Fixed on `fix/559-searchindex-progress`, merged into `main` in `3bb5c48b`. |
| **Notes**        | Found as an intermittent test failure on 2026-11-30 and fixed the same day.                                                                                                                                                                                                                                    |

### [bug] Live compose check can inspect the wrong stored message

| Field            | Details                                                                                                                                                                                                                                                                          |
| ---------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Issue**        | [#542](https://github.com/mikepadiernos/plasma-impresario/issues/542)                                                                                                                                                                                                            |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                                                                                |
| **Reproduction** | Run `live-imap-compose.sh` several times; `bccAndHeaderSafety` failed once in three runs.                                                                                                                                                                                        |
| **Expected**     | The check reads the stored Sent copy of its own message, which keeps `Bcc: dave@example.test`.                                                                                                                                                                                   |
| **Actual**       | `newestStoredMessage()` in `tests/Gui/test_LiveImapCompose.cpp` sorted Maildir files by modification time, which has one-second resolution, so it picked an earlier "Fwd: Quarterly plan" message stored in the same second.                                                     |
| **Fix**          | `storedMessageWithId()` finds the stored message by its `Message-ID` header, in both the Bcc check and the rules Archive check. Fixed in [PR #544](https://github.com/mikepadiernos/plasma-impresario/pull/544); `live-imap-compose.sh` passed 9 of 9 on three consecutive runs. |
| **Notes**        | A test bug, not a composer bug; found and fixed 2026-11-29.                                                                                                                                                                                                                      |

### [bug] Icon install creates icon-theme.cache in a staged prefix without one

| Field            | Details                                                                                                                                                                                                                                                                        |
| ---------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| **Issue**        | [#541](https://github.com/mikepadiernos/plasma-impresario/issues/541)                                                                                                                                                                                                          |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                                                                              |
| **Reproduction** | Run `test_ApplicationIconInstall`, which installs the `ApplicationIcon` component with `DESTDIR` into a prefix that has no hicolor cache.                                                                                                                                      |
| **Expected**     | The SVG is installed and no `icon-theme.cache` is created.                                                                                                                                                                                                                     |
| **Actual**       | `tests/test_icon_install.py:50` finds an `icon-theme.cache` in the staged theme directory.                                                                                                                                                                                     |
| **Cause**        | `cmake/RefreshIconCache.cmake.in` always ran `gtk-update-icon-cache --force`, which created a cache in a staged prefix that never shipped one.                                                                                                                                 |
| **Fix**          | The script returns early when the theme has no `icon-theme.cache`, so GTK reads the theme from its directories. The existing-cache refresh from #241 is unchanged. Merged through PR #569 (`c989d7f5`). The test passes in the container and fails at line 50 without the fix. |
| **Notes**        | Found 2026-11-29. Related to [#241](https://github.com/mikepadiernos/plasma-impresario/issues/241), which added the cache refresh.                                                                                                                                             |

### [bug] Account switcher hidden in test_MainWindowAccounts focusFollowsScreenOrder

| Field            | Details                                                                                                                                                                                                                                                                    |
| ---------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Issue**        | [#540](https://github.com/mikepadiernos/plasma-impresario/issues/540)                                                                                                                                                                                                      |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                                                                          |
| **Reproduction** | Run `test_MainWindowAccounts_focusFollowsScreenOrder` offscreen in the dev container.                                                                                                                                                                                      |
| **Expected**     | With two seeded accounts and the shell header shown, account switching sits in the sidebar headers, the account combo stays hidden, and focus follows screen order.                                                                                                        |
| **Actual**       | `switcher->isVisible()` was false at `tests/Gui/test_MainWindowAccounts.cpp:863`.                                                                                                                                                                                          |
| **Cause**        | The test was stale. Account switching moved into the sidebar headers in `44d78c4a`, which hid the account combo, but the test still expected it.                                                                                                                           |
| **Fix**          | The test now expects the `ShellHeader` stop, shows it explicitly, and asserts the combo stays hidden while the sidebar is visible. Merged through PR #566 (`125abee8`). `focusFollowsScreenOrder` passes; the two remaining failures in the full binary are #567 and #568. |
| **Notes**        | Fails on `main` (1c858a1c) and on the Phase 2 branch; found 2026-11-29. Other cases in the same test pass.                                                                                                                                                                 |

### [bug] Header backfill fetches unexpected UID ranges in test_Imap_HeaderBackfill

| Field            | Details                                                                                                                                                                                                                                                                           |
| ---------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Issue**        | [#539](https://github.com/mikepadiernos/plasma-impresario/issues/539)                                                                                                                                                                                                             |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                                                                                 |
| **Reproduction** | Run `test_Imap_HeaderBackfill` in the dev container (Fedora 44, Qt 6.11.2).                                                                                                                                                                                                       |
| **Expected**     | Header backfill fetches the expected UID batches, waits for the user and stops at its limit.                                                                                                                                                                                      |
| **Actual**       | Four cases fail: the UID ranges differ from the expected ones (for example `8:10` instead of `5:6,8`), and `testWaitsForTheUser` sends a fetch when nothing is expected.                                                                                                          |
| **Cause**        | `canRetryHeaderOnce()` in `src/Imap/Model/HeaderBackfill.cpp` also retried messages still marked loading. A message that got a partial answer stays loading with no request in flight, so the backfill asked for it again and fetched the same UIDs.                              |
| **Fix**          | Retry applies only to messages the server left out of an answer (`isUnavailable()`). The test expectations were right; the implementation was wrong. Merged through PR #565 (`77133d5b`). `test_Imap_HeaderBackfill` passes 14/14 in the container, and all 27 `Imap` tests pass. |
| **Notes**        | Fails on `main` (1c858a1c) and on the Phase 2 branch; found 2026-11-29.                                                                                                                                                                                                           |

### [bug] Threading options are unavailable in some message list configurations

| Field            | Details                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                      |
| ---------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Issue**        | [#532](https://github.com/mikepadiernos/plasma-impresario/issues/532)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            |
| **Reproduction** | In a folder with messages, switch threading/grouping modes between conversation, sender and topic, then change sorting, row density, message rows and available list views/layouts.                                                                                                                                                                                                                                                                                                                                                                                                          |
| **Expected**     | Threading by conversation, sender or topic stays available and behaves consistently for every sorting mode, row density, message-row mode and message-list view.                                                                                                                                                                                                                                                                                                                                                                                                                             |
| **Actual**       | In some combinations/views, threading options are unavailable or not applied consistently, which forces flat listing and inconsistent conversation behavior.                                                                                                                                                                                                                                                                                                                                                                                                                                 |
| **Fix**          | Unified and search-backed message lists now keep local Group By available (including Sender and Subject) while leaving server-side Conversation threading disabled there. The grouping model now follows the active flat model (folder vs unified), and folder-only actions remain disabled in Unified Inbox. Fixed in [PR #535](https://github.com/mikepadiernos/plasma-impresario/pull/535) (merge commit 3b5ccabe, 2026-11-29). Covered by `test_MainWindowAccounts::unifiedInboxOffline`, with additional checks for grouping, sorting, row density and message-row layout interactions. |
| **Notes**        | User-reported requirement: threading should work by conversation, sender and topic across sorting, row density, message rows and any message-list view. Related history: [#85](https://github.com/mikepadiernos/plasma-impresario/issues/85), [#312](https://github.com/mikepadiernos/plasma-impresario/issues/312).                                                                                                                                                                                                                                                                         |

### [bug] Message list stays empty after going online again

| Field            | Details                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                         |
| ---------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Issue**        | [#446](https://github.com/mikepadiernos/plasma-impresario/issues/446)                                                                                                                                                                                                                                                                                                                                                                                                                                           |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                                                                                                                                                                                                                                                                                                               |
| **Reproduction** | Open a folder, go offline, optionally open a message whose body is not downloaded, then go online again.                                                                                                                                                                                                                                                                                                                                                                                                        |
| **Expected**     | The folder's messages are listed again and the open message loads.                                                                                                                                                                                                                                                                                                                                                                                                                                              |
| **Actual**       | Going online reloads the folder list, which replaces every folder item. The message list belonged to the removed item, so it was emptied and nothing reopened the folder. The old item could still be selected meanwhile, for example to load the open message, and its UNSELECT was then answered after the SELECT of the new item had been sent; the UNSELECT reply reset the connection under that SELECT, which failed with "Wrong connection state -- how come that a mailbox was opened in this moment?". |
| **Fix**          | `MsgListModel` reports the mailbox it lost when its item is removed, and the main window reopens the folder of that name, except in the Unified Inbox, which reopens its INBOXes itself. `UnSelectTask` leaves the connection to a SELECT sent after it, and with QRESYNC no longer waits for a CLOSED that will not come. `test_Imap_DisappearingMailboxes` covers both; `test_LiveImapPanels` goes offline and online on a live server and opens a message afterwards.                                        |

### [bug] APPENDUID with several UIDs reads past the end of the response

| Field            | Details                                                                                                                                                                                                                         |
| ---------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Issue**        | [#427](https://github.com/mikepadiernos/plasma-impresario/issues/427)                                                                                                                                                           |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                               |
| **Reproduction** | The server answers an APPEND with a UID set, such as `A003 OK [APPENDUID 38505 3955:3957] APPEND completed`.                                                                                                                    |
| **Expected**     | The response is parsed into the UIDVALIDITY and the UIDs, or rejected as malformed.                                                                                                                                             |
| **Actual**       | `LowLevelParser::getSequence()` expects a trailing CRLF, which the APPENDUID branch does not add, so a UID set reads past the end of the buffer. Debug builds abort on `ASSERT: "n <= d.size - pos"`.                           |
| **Fix**          | Append the CRLF that `getSequence()` expects before parsing the UID set, as COPYUID parsing does, and check for trailing garbage before it. `test_Imap_Parser_parse` covers a UID list, a UID range and garbage after the UIDs. |

### [bug] Message list view can crash while being destroyed

| Field            | Details                                                                                                                                                                                                                                                 |
| ---------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Issue**        | [#426](https://github.com/mikepadiernos/plasma-impresario/issues/426)                                                                                                                                                                                   |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                                                       |
| **Reproduction** | Delete a message list view while its header still reports a geometry change, for example right after a resize.                                                                                                                                          |
| **Expected**     | The view is destroyed cleanly.                                                                                                                                                                                                                          |
| **Actual**       | The header is deleted after `~MsgListView` has run, and its late `geometriesChanged` signal still calls `slotFixSize()` on the partly destroyed view. `test_MsgListViewSelection` on the M03 branch disconnected the signal by hand to avoid the crash. |
| **Fix**          | Disconnect the header's signals from the view in `~MsgListView`, before QWidget deletes the header. `test_MsgListViewTeardown` destroys a shown, resized view and emits the signals of a header that outlives its view.                                 |

### [bug] Threaded quick search sends search words unquoted

| Field            | Details                                                                                                                                                                                                                                                               |
| ---------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Issue**        | [#425](https://github.com/mikepadiernos/plasma-impresario/issues/425)                                                                                                                                                                                                 |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                                                                     |
| **Reproduction** | Turn on threading in a folder on a server with THREAD, then quick-search for two words, such as `quarterly report`.                                                                                                                                                   |
| **Expected**     | The client sends `UID THREAD REFS utf-8 SUBJECT "quarterly report"` and shows the matching threads.                                                                                                                                                                   |
| **Actual**       | Every THREAD search criterion was sent as an atom, `SUBJECT quarterly report`, so the server rejected the command or searched for other words.                                                                                                                        |
| **Fix**          | Encode THREAD search criteria as SORT and SEARCH do: a single pre-formatted criterion is sent as is, and other values are quoted when needed. Incremental threading passes its `INTHREAD` criterion pre-formatted. `test_Imap_Threading` covers a value with a space. |

### [bug] Reply to All but Me keeps the user's address without an identity

| Field            | Details                                                                                                                                                                                                                                                            |
| ---------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| **Issue**        | [#376](https://github.com/mikepadiernos/plasma-impresario/issues/376)                                                                                                                                                                                              |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                                                                  |
| **Reproduction** | Set an account to **No identity**, then use _Reply to All but Me_ on a message addressed to the account.                                                                                                                                                           |
| **Expected**     | The account's own address is left out of the recipients.                                                                                                                                                                                                           |
| **Actual**       | With no identities there was no address to exclude, so the reply kept the account's address, like _Reply to All_.                                                                                                                                                  |
| **Fix**          | Treat the account's IMAP user name as one of its own addresses when it is a plain email address, and exclude it in the main window and in the composer, which uses the account it was opened for. `test_AccountIdentities` and `test_Composer_responses` cover it. |

### [bug] An untrusted SMTP certificate cannot be accepted

| Field            | Details                                                                                                                                                                                                                                                                                                                |
| ---------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Issue**        | [#366](https://github.com/mikepadiernos/plasma-impresario/issues/366)                                                                                                                                                                                                                                                  |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                                                                                                                      |
| **Reproduction** | Send a message through an SMTP server whose certificate the system does not trust, such as a self-signed one.                                                                                                                                                                                                          |
| **Expected**     | As with IMAP, the composer shows the certificate and asks whether to trust it, and remembers an accepted public key for the account.                                                                                                                                                                                   |
| **Actual**       | Sending failed with _Cannot send message due to an SSL/TLS error_, and the certificate could not be accepted.                                                                                                                                                                                                          |
| **Fix**          | Pause the TLS handshake on certificate errors and ask in the composer. Continue with an accepted key and remember it per account; accept that key later without asking, and forget it when the SMTP host changes. `test_SmtpClient` covers implicit TLS, STARTTLS, rejection, pinned and changed keys, and cancelling. |

### [bug] Sending hangs when the SMTP connection fails

| Field            | Details                                                                                                                                                                                                                  |
| ---------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| **Issue**        | [#364](https://github.com/mikepadiernos/plasma-impresario/issues/364)                                                                                                                                                    |
| **Status**       | ![Merged][merged]                                                                                                                                                                                                        |
| **Reproduction** | Send a message through an SMTP server that refuses the connection, drops it, or fails the TLS handshake.                                                                                                                 |
| **Expected**     | Sending fails with the connection error, such as _Connection refused_.                                                                                                                                                   |
| **Actual**       | A refused connection reports nothing and sending never finishes; other failures report only a generic message. The SMTP client connected Qt 5's `QAbstractSocket::error` signal by name, which no longer exists in Qt 6. |
| **Fix**          | Connect `errorOccurred`, report each failure once, and ignore errors while closing after `QUIT`. `test_SmtpClient` covers delivery and the three failures.                                                               |

### [bug] Plasma displays a generic icon instead of the application icon

| Field            | Details                                                                                                                          |
| ---------------- | -------------------------------------------------------------------------------------------------------------------------------- |
| **Issue**        | [#241](https://github.com/mikepadiernos/plasma-impresario/issues/241)                                                            |
| **Status**       | ![Merged][merged]                                                                                                                |
| **Reproduction** | Launch the installed application in Plasma with an icon theme containing a generic `plasma` icon, such as Breeze.                |
| **Expected**     | The launcher and task manager show the project icon.                                                                             |
| **Actual**       | The `plasma-impresario` icon name can resolve to the generic `plasma` icon instead of the application icon in the hicolor theme. |
| **Fix**          | Use the application ID as the icon name and refresh an existing hicolor cache during installation.                               |

### [bug] Installed app missing from Plasma application menu

| Field            | Details                                                                                                                       |
| ---------------- | ----------------------------------------------------------------------------------------------------------------------------- |
| **Issue**        | [#228](https://github.com/mikepadiernos/plasma-impresario/issues/228)                                                         |
| **Status**       | ![Merged][merged]                                                                                                             |
| **Reproduction** | Install to `~/.local` and open the Plasma app menu when the session PATH does not include `~/.local/bin`.                     |
| **Expected**     | Plasma Impresario appears and can be launched.                                                                                |
| **Actual**       | The installed desktop entry uses a bare `TryExec` and is hidden when the executable cannot be found in Plasma's session PATH. |
| **Fix**          | Install launchers with absolute executable paths and refresh the Plasma application database after upgrading.                 |

## Report template

Copy this entry above [Fixed issues](#fixed-issues) while the bug is open, and
move it there once fixed. Set **Status** to the issue's board status badge and
add its reference definition at the end of this file if it is missing.

```markdown
### [bug] Short description of the regression

| Field            | Details                                                               |
| ---------------- | --------------------------------------------------------------------- |
| **Issue**        | [#123](https://github.com/mikepadiernos/plasma-impresario/issues/123) |
| **Status**       | ![Backlog][backlog]                                                   |
| **Reproduction** | Starting condition, user action and observed result                   |
| **Expected**     | Required behavior                                                     |
| **Actual**       | Current behavior                                                      |
| **Fix**          | The change and the tests that cover it, once fixed                    |
| **Notes**        | Environment, logs, issue link and follow-up status                    |
```

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[completed]: https://img.shields.io/badge/Completed-2da44e
[fix-in-progress]: https://img.shields.io/badge/Fix_in_progress-9a6700
[fixed]: https://img.shields.io/badge/Fixed-1a7f37
[merged]: https://img.shields.io/badge/Merged-8250df
[needs-verification]: https://img.shields.io/badge/Needs_verification-0969da
[open]: https://img.shields.io/badge/Open-cf222e
