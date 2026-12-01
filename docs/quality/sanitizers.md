# Sanitizer runs

**[Documentation hub](../README.md)** · **[Roadmap](../ROADMAP.md)** ·
**[Release readiness](../RELEASE.md)** · **[Pending tasks](../TODO.md)** ·
**[Caveats](../CAVEATS.md)** · **[Stabilization gate](stabilization-gate.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

This page explains how to build and test Plasma Impresario with
AddressSanitizer (ASan), LeakSanitizer (LSan) and UndefinedBehaviorSanitizer
(UBSan). It records what the first full run on 2026-11-27 found, and which
reports are suppressed and why. This work is
[#481](https://github.com/mikepadiernos/plasma-impresario/issues/481) in
[M10](../ROADMAP.md#m10-reliability-sync-and-notification-quality).

![Issue #481: Merged](https://img.shields.io/badge/%23481-Merged-8250df)
![Run: 2026-11-27](https://img.shields.io/badge/Run-2026--11--27-0969da)
![ThreadSanitizer: not run](https://img.shields.io/badge/ThreadSanitizer-Not_run-6e7781)

Legend: ![Pass][pass] passes with no sanitizer report · ![Fixed][fixed] found
and fixed · ![Suppressed][suppressed] third-party report, suppressed with a
reason · ![Excluded][excluded] left out, with the reason ·
![Limitation][limitation] known limitation, see [caveats](../CAVEATS.md)

> [!IMPORTANT]
>
> A sanitizer report fails the test that caused it. The suppression files name
> third-party code only. A report in Plasma Impresario code is a bug to fix,
> not to suppress.

## Contents

- [How to run](#how-to-run)
- [Environment](#environment)
- [Results](#results)
- [Findings](#findings)
- [Suppressions](#suppressions)
- [Limitations](#limitations)
  - [ThreadSanitizer](#threadsanitizer)

## How to run

The `IMPRESARIO_SANITIZERS` CMake option takes a list of sanitizers, such as
`address;undefined` or `thread`, and needs GCC or Clang. It builds every target
with `-fsanitize=` and `-fno-omit-frame-pointer`. When the option is set, every
test gets `ASAN_OPTIONS`, `LSAN_OPTIONS`, `UBSAN_OPTIONS` and `TSAN_OPTIONS`,
and these point at the suppression files in `tests/`.

```bash
cmake -S . -B build-asan -G Ninja -DCMAKE_BUILD_TYPE=Debug \
    "-DIMPRESARIO_SANITIZERS=address;undefined"
cmake --build build-asan
cd build-asan && QT_QPA_PLATFORM=offscreen ctest --output-on-failure
```

`tools/dev-container/sanitizers.sh` does the same in the
[headless container](../../CONTRIBUTING.md), with `ccache` and
`ctest --timeout 900`. It then runs the seven opt-in live scripts against
disposable Dovecot servers, which serve both IMAP and POP3:

- `live-imap-accounts`
- `live-imap-operations`
- `live-imap-panels`
- `live-imap-search`
- `live-imap-compose`
- `live-pop3`
- `live-imap-workloads`, with 5,000 messages unless
  `PLASMA_TEST_WORKLOAD_MESSAGES` is set

The live JMAP, Nextcloud and clamd scripts are not part of the sanitizer run.

```bash
tools/dev-container/run.sh sh tools/dev-container/sanitizers.sh build-asan -E Cryptography_PGP
```

| Argument or variable    | Effect                                                                                |
| ----------------------- | ------------------------------------------------------------------------------------- |
| First argument          | Build directory, `build-asan` by default                                              |
| Further arguments       | Passed to `ctest`, for example `-R Imap` or `-E Cryptography_PGP`                     |
| `PLASMA_SANITIZERS`     | Sanitizers to build with, `address;undefined` by default                              |
| `PLASMA_SANITIZER_JOBS` | Parallel build jobs, 2 by default; if the parallel build fails, it reruns with `-j 1` |
| `PLASMA_SANITIZER_LIVE` | `0` skips the live scripts                                                            |

The script exits with 1 if any test or live script fails, and with 0
otherwise. The [stabilization gate](stabilization-gate.md) runs it when
`PLASMA_GATE_SANITIZERS=1` is set.

> [!TIP]
>
> A sanitized build needs much more memory. With 8 GB, two jobs can run out of
> memory on `Window.cpp`; the script then finishes the build one job at a time.

UBSan stops at the first report in each test (`halt_on_error=1`). After a fix,
run the test again to see whether it has more.

## Environment

| Item       | Value                                                                                                                             |
| ---------- | --------------------------------------------------------------------------------------------------------------------------------- |
| Host       | Apple M5 Pro, dev container under colima with 4 CPUs and 8 GB of memory                                                           |
| System     | Fedora 44, aarch64                                                                                                                |
| Toolkit    | Qt 6.11.2 (distribution build, not instrumented), GCC 16.2.1                                                                      |
| Build      | Debug configuration with `-fsanitize=address,undefined`, offscreen                                                                |
| Sanitizers | ASan with LSan, `detect_stack_use_after_return`, `strict_string_checks` and `check_initialization_order`; UBSan with stack traces |

## Results

Recorded on 2026-11-27 in the [environment](#environment) above.

| Run                                       | Result                                                   | Status                |
| ----------------------------------------- | -------------------------------------------------------- | --------------------- |
| Unit and offscreen tests                  | 232 of 232, with no sanitizer report                     | ![Pass][pass]         |
| Live IMAP accounts, operations and panels | No sanitizer report                                      | ![Pass][pass]         |
| Live IMAP search and compose              | No sanitizer report                                      | ![Pass][pass]         |
| Live POP3                                 | No sanitizer report                                      | ![Pass][pass]         |
| Live workloads, 5,000 messages            | No sanitizer report                                      | ![Pass][pass]         |
| `test_Cryptography_PGP`                   | Two decryption rows fail the same way without sanitizers | ![Excluded][excluded] |

`test_Cryptography_PGP` is left out of these runs. In this container, its
`testDecryption(valid)` and `testDecryption(expiredKey)` rows fail the same way
without sanitizers, because GpgME reports decryption as failed. Its other rows
pass under the sanitizers with no report.

> [!NOTE]
>
> The [stabilization gate](stabilization-gate.md#result) repeated the run on
> 2026-11-28 with 235 of 235 tests and all seven live scripts, again with no
> report. The suite had grown by three tests since 2026-11-27.

## Findings

Each finding below was fixed in Plasma Impresario code; none is suppressed.

| Kind                 | Where                                       | Cause                                                                                                          | Status          |
| -------------------- | ------------------------------------------- | -------------------------------------------------------------------------------------------------------------- | --------------- |
| UBSan, bad downcast  | `MsgListView::event`                        | Cast every event to `QKeyEvent` before checking its type                                                       | ![Fixed][fixed] |
| UBSan, bad downcast  | Message header event filter in `Window.cpp` | Cast every event to `QMouseEvent` before checking its type                                                     | ![Fixed][fixed] |
| UBSan, bad downcast  | `MessageSelectionRestorer::eventFilter`     | Compared a `QPointer<QTreeView>` with a view that was being destroyed; event types are now checked first       | ![Fixed][fixed] |
| UBSan, bad downcast  | `WebEngineMessagePage` script callbacks     | `~QWebEnginePage` runs pending callbacks after the page's own part is gone, while a `QPointer` still looks set | ![Fixed][fixed] |
| UBSan, overflow      | `test_Imap_Workloads`                       | Signed integer overflow while generating attachment data                                                       | ![Fixed][fixed] |
| ASan, use after free | `test_Imap_CopyAndFlagOperations`           | Read a task's results after the task had deleted itself; they are now taken when it completes                  | ![Fixed][fixed] |
| LSan, leak           | `EnvelopeView::setMessage`                  | A layout item taken out of the layout was never deleted                                                        | ![Fixed][fixed] |
| LSan, leak           | Network status actions in `Window.cpp`      | The offline, expensive and online actions had no parent                                                        | ![Fixed][fixed] |
| LSan, leak           | `TagListWidget`                             | The add button had no parent until it was put in a layout                                                      | ![Fixed][fixed] |
| LSan, leak           | `Streams::IODeviceSocket`                   | The delayed disconnect timer had no parent, so each closed IMAP connection leaked it                           | ![Fixed][fixed] |

## Suppressions

| File               | Entries                                                                                                                                                                                          | Reason                                                                                                    | Status                    |
| ------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | --------------------------------------------------------------------------------------------------------- | ------------------------- |
| `tests/lsan.supp`  | `leak:libQt6WebEngineCore.so`                                                                                                                                                                    | Chromium inside Qt WebEngine keeps caches and singletons for the life of the process and never frees them | ![Suppressed][suppressed] |
| `tests/ubsan.supp` | `function:QtPrivate::QSlotObjectBase::call`, `function:QtPrivate::QSlotObjectBase::destroyIfLastRef`                                                                                             | Qt calls slot objects through function pointers of another type; this is how Qt's signals work            | ![Suppressed][suppressed] |
| `tests/ubsan.supp` | `function:qt_message_print`                                                                                                                                                                      | Qt calls the message handler through a function pointer of another type                                   | ![Suppressed][suppressed] |
| `tests/ubsan.supp` | `vptr:QDBusConnection::~QDBusConnection`, `vptr:boost::detail::shared_count::~shared_count`, `vptr:boost::detail::sp_counted_base::release`, `vptr:boost::detail::sp_counted_base::weak_release` | Type checks on objects whose type information comes from another shared library (Qt D-Bus, Boost)         | ![Suppressed][suppressed] |
| `tests/tsan.supp`  | None                                                                                                                                                                                             | Kept for a [ThreadSanitizer](#threadsanitizer) run with an instrumented Qt                                | ![Limitation][limitation] |

`fake-dev-random`, which the PGP tests preload into the system's `gpg`, is
built with `-fno-sanitize=all`, because `gpg` has no sanitizer runtime.

## Limitations

- ![Limitation][limitation] ThreadSanitizer has not been run; see
  [below](#threadsanitizer).
- ![Excluded][excluded] `test_Cryptography_PGP` is left out of the recorded
  runs; see [results](#results).
- ![Limitation][limitation] The live JMAP, Nextcloud and clamd tests are not
  run under the sanitizers.
- ![Limitation][limitation] Qt and the other libraries are distribution builds
  without instrumentation, so memory errors inside them can go unreported.

Caveat: [Sanitizers and data races](../CAVEATS.md#sanitizers-and-data-races)
([#507](https://github.com/mikepadiernos/plasma-impresario/issues/507)).

### ThreadSanitizer

![Limitation][limitation] ThreadSanitizer has not been run. It needs every
library that shares memory between threads, Qt included, to be built with it;
otherwise Qt's own atomics and locks are reported as races. The container's Qt
is a distribution build, and the image has no `libtsan`. The CMake option
accepts `thread`, and `tests/tsan.supp` is in place for a run with a
TSan-built Qt. See the
[sanitizers caveat](../CAVEATS.md#sanitizers-and-data-races).

[excluded]: https://img.shields.io/badge/Excluded-6e7781
[fixed]: https://img.shields.io/badge/Fixed-1a7f37
[limitation]: https://img.shields.io/badge/Limitation-bc4c00
[pass]: https://img.shields.io/badge/Pass-1a7f37
[suppressed]: https://img.shields.io/badge/Suppressed-6e7781
