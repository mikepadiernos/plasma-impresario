# Performance and resource use

**[Documentation hub](../README.md)** · **[Roadmap](../ROADMAP.md)** ·
**[Pending tasks](../TODO.md)** · **[Bugs](../BUGS.md)** ·
**[Caveats](../CAVEATS.md)** · **[Edge cases](../EDGE.md)** ·
**[Stabilization gate](stabilization-gate.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

This page is the source of truth for the workload measurements and budgets of
large folders, long conversations, bulk changes, attachments, the offline
search index, background header loading and startup. The measurements were
recorded from 2026-11-27 to 2026-11-30 for
[#131](https://github.com/mikepadiernos/plasma-impresario/issues/131),
[#52](https://github.com/mikepadiernos/plasma-impresario/issues/52),
[#357](https://github.com/mikepadiernos/plasma-impresario/issues/357),
[#379](https://github.com/mikepadiernos/plasma-impresario/issues/379),
[#145](https://github.com/mikepadiernos/plasma-impresario/issues/145) and
[#18](https://github.com/mikepadiernos/plasma-impresario/issues/18). Limits
found here are tracked as the
[performance caveat](../CAVEATS.md#performance-and-resource-use)
([#506](https://github.com/mikepadiernos/plasma-impresario/issues/506)).

Legend: ![Within budget][within-budget] stays inside its time and
responsiveness budgets · ![Limitation][limitation] known limitation, see
[caveats](../CAVEATS.md) · ![Not measured][not-measured] no measurement yet ·
![Backlog][backlog] project board status

> [!NOTE]
>
> These are measurements in a Debug configuration, which this project compiles
> with `-O2` and assertions on, in a Linux container: of the IMAP model against
> fake servers, and of the whole window against a local Dovecot server. Only
> [startup](#startup) was also measured in a Release build. They are not
> measurements of a remote server or a Plasma session. Use them to compare
> changes and to spot growth, not as user-facing timings.

## Contents

- [How to run](#how-to-run)
- [Environment](#environment)
- [Results](#results)
- [Four times the size](#four-times-the-size)
- [Live server](#live-server)
- [Removals](#removals)
- [Search index](#search-index)
- [Background header loading](#background-header-loading)
- [Startup](#startup)
- [Findings](#findings)
- [Budgets](#budgets)
- [Not measured yet](#not-measured-yet)

## How to run

The workloads live in `tests/Imap/test_Imap_Workloads.cpp` and run with the
rest of the suite. By default they only check correctness; the variables below
turn on the [budgets](#budgets), change the sizes and write a report. The
[stabilization gate](stabilization-gate.md#how-to-run) runs them with budgets
on.

```bash
cmake --build build --target test_Imap_Workloads
cd build
IMPRESARIO_WORKLOAD_BUDGETS=1 QT_QPA_PLATFORM=offscreen ./test_Imap_Workloads
```

| Variable                      | Effect                                                                                               |
| ----------------------------- | ---------------------------------------------------------------------------------------------------- |
| `IMPRESARIO_WORKLOAD_BUDGETS` | `1` fails a workload that runs over its time budget or blocks the event loop for longer than allowed |
| `IMPRESARIO_WORKLOAD_SCALE`   | Multiplies every size, for example `4` for the [larger run](#four-times-the-size)                    |
| `IMPRESARIO_WORKLOAD_REPORT`  | Appends one tab-separated line per workload: name, items, ms, longest pass, RSS change, peak, budget |

Memory is read from `/proc/self/status` (`VmRSS` and `VmHWM`), so memory
columns are filled in on Linux only. The longest pass is the longest single
event-loop pass while the workload runs, which is how long the window would
stop responding.

## Environment

| Item    | Value                                                                      |
| ------- | -------------------------------------------------------------------------- |
| Host    | Apple M5 Pro, dev container under colima with 4 CPUs and 8 GB of memory    |
| System  | Fedora 44, aarch64                                                         |
| Toolkit | Qt 6.11.2, GCC 16.2.1                                                      |
| Build   | Debug configuration, compiled with `-O2 -g` and assertions on; offscreen   |
| Server  | Fake IMAP connection in the test fixture; responses are injected, not sent |
| Method  | Median of three runs at scale 1                                            |

## Results

Recorded on 2026-11-27 in the [environment](#environment) above; the removal
rows were measured again on 2026-11-30, after [removals](#removals) were
tuned.

| Workload                                 | Size                                 | Time       | Longest pass | Memory                             | Status                          |
| ---------------------------------------- | ------------------------------------ | ---------- | ------------ | ---------------------------------- | ------------------------------- |
| Large-folder sync                        | 50,000 messages                      | ~215 ms    | not measured | +44 MiB, about 0.9 KiB per message | ![Within budget][within-budget] |
| Unread quick filter on and off           | 50,000 messages                      | ~110 ms    | 70 to 100 ms | —                                  | ![Within budget][within-budget] |
| Long conversation                        | 2,000 messages, 200-deep reply chain | 1 to 2 ms  | —            | —                                  | ![Within budget][within-budget] |
| Bulk mark as read                        | 10,000 messages                      | ~33 ms     | ~21 ms       | +2 to 4 MiB                        | ![Within budget][within-budget] |
| Removal reported one `EXPUNGE` at a time | 10,000 of 50,000 messages            | ~170 ms    | ~16 ms       | —                                  | ![Within budget][within-budget] |
| Removal reported as one `VANISHED` range | 10,000 of 50,000 messages            | ~2 ms      | ~2 ms        | —                                  | ![Within budget][within-budget] |
| Every fifth message in one `VANISHED`    | 10,000 of 50,000 messages            | ~35 ms     | ~34 ms       | —                                  | ![Within budget][within-budget] |
| Message with many attachments            | 200 attachments                      | under 2 ms | —            | +0.5 MiB                           | ![Within budget][within-budget] |
| Large attachment opened                  | 20 MiB                               | ~53 ms     | ~35 ms       | +47 MiB, about 2.3 times its size  | ![Within budget][within-budget] |

The sync workload runs synchronously inside the fixture, so its longest pass is
not measured separately.

## Four times the size

The same workloads with `IMPRESARIO_WORKLOAD_SCALE=4`, run once to show how
they grow. Budgets are not enforced at this scale.

<details>
<summary>Results at four times the size</summary>

| Workload                                 | Size                       | Time   | Longest pass | Memory   |
| ---------------------------------------- | -------------------------- | ------ | ------------ | -------- |
| Large-folder sync                        | 200,000 messages           | 1.24 s | —            | +173 MiB |
| Unread quick filter on and off           | 200,000 messages           | 1.45 s | 1.2 s        | —        |
| Long conversation                        | 8,000 messages             | 4 ms   | —            | —        |
| Bulk mark as read                        | 40,000 messages            | 126 ms | —            | —        |
| Removal reported one `EXPUNGE` at a time | 40,000 of 200,000 messages | 2.6 s  | 60 ms        | —        |
| Removal reported as one `VANISHED` range | 40,000 of 200,000 messages | 11 ms  | 11 ms        | —        |
| Every fifth message in one `VANISHED`    | 40,000 of 200,000 messages | 0.48 s | 0.48 s       | —        |
| Message with many attachments            | 800 attachments            | 5 ms   | —            | —        |
| Large attachment opened                  | 80 MiB                     | 193 ms | 157 ms       | +83 MiB  |

</details>

## Live server

The live workloads drive the whole main window, offscreen, against a disposable
Dovecot server in the development container, recorded on 2026-11-27 for
[#52](https://github.com/mikepadiernos/plasma-impresario/issues/52). The
script seeds an INBOX of 50,000 messages, every tenth one unread, a 500-message
reply chain and messages with many attachments and with one large attachment,
lets the server index them, and deletes the server and its data when it exits.

```bash
tools/dev-container/run.sh sh tools/dev-container/live-imap-workloads.sh build
```

| Variable                            | Default | Effect                                                    |
| ----------------------------------- | ------- | --------------------------------------------------------- |
| `PLASMA_TEST_WORKLOAD_MESSAGES`     | 50000   | Messages in INBOX                                         |
| `PLASMA_TEST_WORKLOAD_CONVERSATION` | 500     | Messages in the reply chain                               |
| `PLASMA_TEST_WORKLOAD_ATTACHMENTS`  | 200     | Attachments in one message                                |
| `PLASMA_TEST_WORKLOAD_MIB`          | 20      | Size of the large attachment in MiB                       |
| `PLASMA_TEST_WORKLOAD_REPORT`       | unset   | Appends one tab-separated line per step to the named file |

The server is Dovecot 2.4.5 with QRESYNC on the same machine, so the times
include the server but no network latency. The removal step deletes a fifth of
INBOX through `doveadm` while the window is open, as another client would; the
server then reports it as `VANISHED` ranges. The test itself is
`tests/Gui/test_LiveImapWorkloads.cpp`; it is built with the other tests but is
not part of `ctest`.

The first profile showed three costs that the fake-server workloads could not
see, because they do not include the window:

- Every changed message updated every message action at once. The window now
  updates its actions once after each burst of changes.
- The Delete action set its icon again each time, which repainted every button
  showing it. It now changes only when its mode changes.
- The message list restored its scroll position after each run of inserted or
  removed rows, which laid out the whole list again each time. It now restores
  the position once, before the list is painted again.

Median of three runs, before and after these changes:

| Step                            | Size                      | Before: time | Before: longest pass | After: time | After: longest pass | Memory after |
| ------------------------------- | ------------------------- | ------------ | -------------------- | ----------- | ------------------- | ------------ |
| Open the folder                 | 50,000 messages           | ~56 s        | ~12.6 s              | ~0.57 s     | ~75 ms              | +20 MiB      |
| Unread quick filter             | 50,000 messages           | ~16 s        | ~16 s                | ~97 ms      | ~97 ms              | —            |
| Mark the folder read            | 5,000 unread messages     | ~7.4 s       | ~6.8 s               | ~171 ms     | ~29 ms              | —            |
| Another client removes messages | 10,000 of 50,000 messages | ~22 s        | ~17 s                | ~6.2 s      | ~463 ms             | —            |
| Long conversation in threads    | 500 messages              | ~2.4 s       | ~0.44 s              | ~77 ms      | ~24 ms              | —            |
| Message with many attachments   | 200 attachments           | ~35 ms       | —                    | ~32 ms      | ~32 ms              | +2.5 MiB     |
| Large attachment opened         | 20 MiB                    | ~480 ms      | ~113 ms              | ~494 ms     | ~117 ms             | +7 MiB       |

The server's own removal through `doveadm` takes about 0.2 s, so the removal
step is almost entirely the window applying it. The whole process uses about
215 MiB after opening the folder. At 5,000 messages the folder opened in 0.8 s
before the changes, so the old costs grew with the square of the folder size.
Since the [removal tuning](#removals), the removal step takes about 0.1 s in
the window.

## Removals

Tuned on 2026-11-30 for
[#18](https://github.com/mikepadiernos/plasma-impresario/issues/18).
Removing a message used to renumber every later message at once, so removing
many messages grew with the square of the folder size, and a `VANISHED`
response was applied one message at a time in a single pass. Now:

- A removal only records the first row whose number may be out of date, and
  the list renumbers once, when a row is next asked for.
- When every message's UID is known, a `VANISHED` response removes each run of
  adjacent messages at once. Right after new arrivals, while some UIDs are
  still unknown, it keeps removing one message at a time.

Median of three runs, in the [environment](#environment) above and against the
[live server](#live-server):

| Workload                        | Size                       | Before: time | Before: longest pass | After: time | After: longest pass |
| ------------------------------- | -------------------------- | ------------ | -------------------- | ----------- | ------------------- |
| One `EXPUNGE` at a time         | 10,000 of 50,000 messages  | 616 ms       | 15 ms                | 172 ms      | 16 ms               |
| One `EXPUNGE` at a time         | 40,000 of 200,000 messages | 10.5 s       | 60 ms                | 2.6 s       | 60 ms               |
| One `VANISHED` range            | 10,000 of 50,000 messages  | 444 ms       | 444 ms               | 2 ms        | 2 ms                |
| One `VANISHED` range            | 40,000 of 200,000 messages | 7.3 s        | 7.3 s                | 11 ms       | 11 ms               |
| Every fifth message, `VANISHED` | 10,000 of 50,000 messages  | not measured | not measured         | 35 ms       | 34 ms               |
| Every fifth message, `VANISHED` | 40,000 of 200,000 messages | not measured | not measured         | 0.48 s      | 0.48 s              |
| Live: another client removes    | 10,000 of 50,000 messages  | ~6.2 s       | ~463 ms              | ~0.1 s      | ~77 ms              |

Every fifth message is the worst case for one response: each removed message
is its own run, and each run moves the rest of the list once, so the time
still grows with the number of runs times the folder size, in a single pass.
The live run keeps the server's own removal through `doveadm`, about 0.2 s,
out of the window's time.

## Search index

The offline search index has its own workload, `testWorkload` in
`tests/Misc/test_SearchIndex.cpp`, recorded on 2026-11-28 for
[#357](https://github.com/mikepadiernos/plasma-impresario/issues/357). It
fills a persistent cache with 2,000 messages, times `IMPRESARIO_WORKLOAD_SCALE`,
a quarter of them without downloaded text, builds the index the way the
application does, without the pause between batches, and then searches,
updates and checks it. It reads the same variables as the IMAP workloads.

```bash
cmake --build build --target test_SearchIndex
cd build
IMPRESARIO_WORKLOAD_SCALE=25 IMPRESARIO_WORKLOAD_BUDGETS=1 QT_QPA_PLATFORM=offscreen ./test_SearchIndex testWorkload
```

One run in the [same environment](#environment), with the cache in a
temporary folder:

| Step                                       | 2,000 messages | 50,000 messages | Longest pass at 50,000 | Status                          |
| ------------------------------------------ | -------------- | --------------- | ---------------------- | ------------------------------- |
| Build the index                            | 122 ms         | 3.4 s           | 49 ms                  | ![Within budget][within-budget] |
| Disk use                                   | 784 B/message  | 811 B/message   | —                      | ![Within budget][within-budget] |
| Search a subject word                      | 0.2 ms         | 3.9 ms          | —                      | ![Within budget][within-budget] |
| Search a sender                            | 0.2 ms         | 3.2 ms          | —                      | ![Within budget][within-budget] |
| Search a word in 75% of messages           | 0.8 ms         | 22 ms           | —                      | ![Within budget][within-budget] |
| Search a rare word                         | 0.2 ms         | 5.8 ms          | —                      | ![Within budget][within-budget] |
| Search a flag (`UNSEEN`)                   | 0.2 ms         | 5.8 ms          | —                      | ![Within budget][within-budget] |
| Search text, a date and a flag             | 0.3 ms         | 9.2 ms          | —                      | ![Within budget][within-budget] |
| Update, nothing changed, with CONDSTORE    | under 1 ms     | 1 ms            | under 1 ms             | ![Within budget][within-budget] |
| Update, nothing changed, without CONDSTORE | 5 ms           | 156 ms          | 28 ms                  | ![Within budget][within-budget] |
| Quick check, run when the index opens      | under 1 ms     | 6 ms            | 6 ms                   | ![Within budget][within-budget] |
| Thorough check (FTS5 `integrity-check`)    | 8 ms           | 210 ms          | 210 ms                 | ![Limitation][limitation]       |

Searches are the median of five runs. Disk use is what SQLite's `dbstat`
table reports for the index tables; a library built without it reports -1.
With CONDSTORE, an update skips each folder whose HIGHESTMODSEQ, UIDNEXT and
message count are unchanged and which the model did not report as changed;
without it, every message's flags are compared again. The thorough check reads
the whole full-text index in one pass, so it is not run on its own; the quick
check, which compares the message and text counts, runs whenever the index is
opened.

The budgets, enforced with `IMPRESARIO_WORKLOAD_BUDGETS=1`, are 250 ms per
event-loop pass while building or updating, 500 ms per search, a build of
5,000 ms or 0.2 ms per message, whichever is larger, and an unchanged update
with CONDSTORE of 100 ms.

## Background header loading

Measured on 2026-11-28 for
[#379](https://github.com/mikepadiernos/plasma-impresario/issues/379): a folder
of 50,000 messages, 500 of them from the last 30 days, is synchronized, and the
background loader then asks for headers while the fake server answers at once.
The loader stops at its default limit of 5,000 messages. Run it with
`test_Imap_Workloads testHeaderBackfill`; the median of three runs is shown.

| Step                      | Headers | Time    | Longest pass | Memory   | Status                          |
| ------------------------- | ------- | ------- | ------------ | -------- | ------------------------------- |
| Recent messages, 100 each | 500     | ~321 ms | ~15 ms       | +0.8 MiB | ![Within budget][within-budget] |
| Older messages, 50 each   | 4,500   | ~4.45 s | ~22 ms       | +2 MiB   | ![Within budget][within-budget] |

Most of the time is the 50 ms the loader waits before it looks again whether the
connection is free, once per batch: 90 batches of older messages take about
4.5 s of waiting. Against a real server, each batch also waits for the server's
answer, and anything the user asks for in the meantime goes first.

> [!NOTE]
>
> This measurement predates two later changes from 2026-11-28
> ([PR #528](https://github.com/mikepadiernos/plasma-impresario/pull/528),
> commits `7fb6d801` and `7cad405d`): headers already in the cache no longer
> count toward the 5,000-message limit, which now applies only to headers
> fetched from the server, and a message the server leaves out of its answer is
> asked for once more during the same synchronization. It has not been
> repeated since. See the
> [background header loading caveat](../CAVEATS.md#background-header-loading)
> ([#509](https://github.com/mikepadiernos/plasma-impresario/issues/509)).

## Startup

Measured on 2026-11-30 for
[#145](https://github.com/mikepadiernos/plasma-impresario/issues/145) with
`tools/benchmark-startup.py`, 10 runs per mode, in the
[environment](#environment) above: once in the Debug build and once in a Release
build compiled with `-O3 -DNDEBUG`.

```bash
cmake --build build --target trojita
python3 tools/benchmark-startup.py --app build/plasma-impresario            # 10 cold and 10 warm runs
python3 tools/benchmark-startup.py --app build/plasma-impresario --budgets  # fail when over budget
```

The harness starts the application offscreen with an isolated home folder,
which holds one IMAP account that starts offline, and a private D-Bus session
bus, so that no network is used and no running instance is reused. With
`IMPRESARIO_STARTUP_TRACE` set, the application appends timing marks
(`src/UiUtils/StartupTrace.h`); with `IMPRESARIO_STARTUP_TRACE_EXIT=1` as
well, it opens the settings twice once the window responds, then quits. Times
run from just before the process is started, on the monotonic clock the marks
share, so the harness runs on Linux only. `test_StartupBenchmark` runs one cold
and one warm start in the suite and fails when a mark is missing or the
application does not exit.

| Term                   | Meaning                                                                                                          |
| ---------------------- | ---------------------------------------------------------------------------------------------------------------- |
| Cold                   | A fresh profile for every run: no cache, saved state or window layout                                            |
| Warm                   | One profile reused after a priming run, which is not counted                                                     |
| Ready                  | The first event-loop pass after the window is first shown, when it would answer input                            |
| Operating-system cache | Warm in every run: `/proc/sys/vm/drop_caches` cannot be written in the container, so disk reads are not measured |

Medians of 10 runs:

| Phase                               | Debug, cold | Debug, warm | Release, cold | Release, warm |
| ----------------------------------- | ----------- | ----------- | ------------- | ------------- |
| Process start to `main()`           | 235 ms      | 238 ms      | 237 ms        | 237 ms        |
| Process start to window constructed | 432 ms      | 404 ms      | 437 ms        | 400 ms        |
| Process start to window ready       | 446 ms      | 420 ms      | 451 ms        | 415 ms        |
| Settings, first open to ready       | 30 ms       | 31 ms       | 30 ms         | 31 ms         |
| Settings, second open to ready      | 21 ms       | 21 ms       | 21 ms         | 21 ms         |
| Whole run, start to exit            | 567 ms      | 519 ms      | 568 ms        | 516 ms        |
| Resident memory, window ready       | 150.0 MB    | 145.6 MB    | 148.7 MB      | 145.7 MB      |
| Resident memory, settings opened    | 155.3 MB    | 155.9 MB    | 155.2 MB      | 154.6 MB      |

Every run reached a ready window within 15% of its median: from 437 to 472 ms
cold and 406 to 425 ms warm in Debug, and from 438 to 518 ms cold and 409 to
437 ms warm in Release.

Where the time goes:

- **Before `main()`, about 235 ms.** The binary loads 461 shared libraries and
  applies about 230,000 symbol relocations before any of its own code runs.
  Loading QtWebEngine and the libraries it needs takes about 183 ms on its own
  in a fresh process, the KDE Frameworks about 62 ms and QtWidgets about 7 ms.
  This is why the Release build is no faster.
- **Building the main window, about 165 to 195 ms.** Warm runs are about 30 ms
  faster here; the difference is probably the caches a first start writes into
  the home folder, such as fontconfig's, which a cold profile lacks.
- **Showing the window and answering input, under 15 ms** offscreen. Painting
  in a Plasma session is not measured.
- **The settings dialog** is ready about 30 ms after it is requested, and about
  21 ms the second time.

No change was made against this baseline. The settings dialog is already fast,
so loading its pages on demand would save little; the largest cost is loading
QtWebEngine at startup, described under [findings](#findings).

## Findings

- ![Within budget][within-budget] Sync, conversations, bulk flag changes and
  attachments grow about linearly with their size.
- ![Within budget][within-budget] The [search index](#search-index) grows
  about linearly, at about 0.8 KB per message, and keeps each event-loop pass
  under 50 ms while it builds. Without CONDSTORE, every update compares every
  cached message's flags again, about 156 ms per 50,000 messages.
- ![Within budget][within-budget] [Background header
  loading](#background-header-loading) keeps each event-loop pass under 25 ms
  and loads the 500 recent headers of a 50,000-message folder in about 0.3 s
  after the folder is open.
- ![Within budget][within-budget] [Startup](#startup) reaches a responding
  window in about 0.42 to 0.45 s offscreen, in Debug and Release alike, and
  opens the settings in about 30 ms.
- ![Limitation][limitation] **QtWebEngine is loaded before the application
  starts.** Loading it takes about 0.18 s of the roughly 0.24 s spent before
  `main()`, although only the message reader and the message source view use
  it, and only once a message is shown. Loading it later is a design change,
  not a tuning step: `main()` registers the reader's URL scheme with it before
  the application object exists, as QtWebEngine requires.
- ![Within budget][within-budget] **[Removals](#removals) grow about
  linearly** when the removed messages are adjacent: one `VANISHED` range of
  40,000 of 200,000 messages takes about 11 ms, and the same removal one
  `EXPUNGE` at a time about 2.6 s, keeping the window responding. Against the
  [live server](#live-server), another client removing 10,000 of 50,000
  messages takes about 0.1 s in the window.
- ![Limitation][limitation] **Scattered removals still take one pass.** One
  `VANISHED` response naming every fifth message takes about 35 ms at 50,000
  messages and 0.48 s at 200,000, during which the window does not respond.
- ![Limitation][limitation] **Quick filters re-filter the whole list in one
  pass**, which blocks the window for about 1.2 s at 200,000 messages.
- ![Limitation][limitation] **An opened attachment stays in memory** at about
  2.3 times its decoded size while it is open.

Details, workarounds and proposed improvements are in the
[performance caveat](../CAVEATS.md#performance-and-resource-use).

## Budgets

With `IMPRESARIO_WORKLOAD_BUDGETS=1`, each workload must finish within its time
budget, and no single event-loop pass may take longer than 250 ms.

| Workload                  | Time budget | Pass budget  |
| ------------------------- | ----------- | ------------ |
| `sync-large-folder`       | 3,000 ms    | not measured |
| `filter-large-folder`     | 1,500 ms    | 250 ms       |
| `long-conversation`       | 500 ms      | 250 ms       |
| `bulk-mark-read`          | 1,000 ms    | 250 ms       |
| `bulk-expunge`            | 8,000 ms    | 250 ms       |
| `bulk-vanished`           | 3,000 ms    | 250 ms       |
| `scattered-vanished`      | 3,000 ms    | 250 ms       |
| `many-attachments`        | 500 ms      | 250 ms       |
| `large-attachment`        | 2,000 ms    | 250 ms       |
| `backfill-recent-headers` | 3,000 ms    | 250 ms       |
| `backfill-older-headers`  | 60,000 ms   | 250 ms       |

The budgets are several times the measured values so that slower machines and
loaded CI runners pass; they catch large regressions, not small ones. The
search index budgets are listed under [search index](#search-index).

`tools/benchmark-startup.py --budgets` fails when a median of its runs is over
one of these:

| Startup measurement            | Budget   |
| ------------------------------ | -------- |
| Process start to window ready  | 2,000 ms |
| Settings, first open to ready  | 500 ms   |
| Settings, second open to ready | 250 ms   |
| Resident memory, window ready  | 300 MB   |

## Not measured yet

| Area                                 | Status                        | Plan                                                                                                      |
| ------------------------------------ | ----------------------------- | --------------------------------------------------------------------------------------------------------- |
| Network latency                      | ![Not measured][not-measured] | Repeat the [live workloads](#live-server) with added latency, or against a remote test server             |
| A Release build                      | ![Not measured][not-measured] | Repeat the workloads in a Release build; only [startup](#startup) has been measured in one                |
| Painting the message list and reader | ![Not measured][not-measured] | Measure with the GUI drawing, in a Plasma session                                                         |
| Startup from an emptied disk cache   | ![Not measured][not-measured] | Run the [startup benchmark](#startup) as root outside a container, or after a reboot, in a Plasma session |

[limitation]: https://img.shields.io/badge/Limitation-bc4c00
[not-measured]: https://img.shields.io/badge/Not_measured-6e7781
[within-budget]: https://img.shields.io/badge/Within_budget-1a7f37
