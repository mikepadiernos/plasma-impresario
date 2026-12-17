# Static analysis classification

**[Documentation hub](../README.md)** · **[Roadmap](../ROADMAP.md)** ·
**[Pending tasks](../TODO.md)** · **[Caveats](../CAVEATS.md)** ·
**[Edge cases](../EDGE.md)** · **[Security review](security-review.md)** ·
**[Release gate](release-gate.md)** · **[Sanitizer runs](sanitizers.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

![Issue #483][badge-issue] ![Recorded 2026-12-01][badge-date]
![PVS-Studio: not run][badge-pvs]

This page classifies the findings of three open static analyzers against the
[C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines)
and the KDE and Qt conventions that Plasma Impresario follows, for
[#483](https://github.com/mikepadiernos/plasma-impresario/issues/483) in
[M13.01](../ROADMAP.md#m13-refinements). It records what each analyzer found,
what was fixed, which findings follow a convention the check does not model,
what was deferred, and every limitation of the analyzers and of this review.
The [security review](security-review.md) of
[#148](https://github.com/mikepadiernos/plasma-impresario/issues/148) covers the
security-focused checks, hardening and dependencies.

> [!IMPORTANT]
>
> A clean analyzer report does not show that the code is correct. Each
> analyzer models C++ and Qt only in part, checks with hundreds of findings
> were classified by pattern rather than one by one, and some units could not
> be analyzed at all. Read the [limitations](#analyzer-limitations) before
> relying on a result.

**Legend:** ![Fixed][fixed] found by this review and fixed ·
![Verified][verified] checked and correct ·
![Convention][convention] follows a KDE or Qt convention that the check does
not model ·
![False positive][false-positive] reviewed, not a defect ·
![Limitation][limitation] a known gap in the analyzer or the review

## Contents

- [Summary](#summary)
- [Environment and tools](#environment-and-tools)
- [Conventions used to classify](#conventions-used-to-classify)
- [clang-tidy Core Guidelines checks](#clang-tidy-core-guidelines-checks)
- [clazy](#clazy)
- [GCC static analyzer](#gcc-static-analyzer)
- [PVS-Studio](#pvs-studio)
- [Fixes](#fixes)
- [Analyzer limitations](#analyzer-limitations)
- [Residual risks](#residual-risks)
- [How to repeat](#how-to-repeat)

## Summary

| Analyzer                                                    | Findings                        | Result                                                                                                                                                                                                                                         |
| ----------------------------------------------------------- | ------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [clang-tidy](#clang-tidy-core-guidelines-checks)            | 4463, 4245 outside bundled code | ![Fixed][fixed] 2 defects found through the findings and 30 missing `override`s; ![Convention][convention] most of the rest is Qt ownership, int-indexed models and layout metrics; ![Fixed][fixed] 92 uninitialized locals initialized in #20 |
| [clazy](#clazy)                                             | 217                             | ![Fixed][fixed] a use after free, 6 smaller findings and a crash of clazy itself; ![Convention][convention] 127 detaching range loops are performance only; ![False positive][false-positive] 7                                                |
| [GCC `-fanalyzer`](#gcc-static-analyzer)                    | 60, then 58                     | ![Fixed][fixed] 2 OAuth races behind 2 findings; ![Convention][convention] IMAP tasks and widgets that hold a `QPointer` by design; ![Limitation][limitation] 14 of 361 units not analyzed                                                     |
| [PVS-Studio](#pvs-studio)                                   | —                               | ![Limitation][limitation] not run: its Linux packages are x86-64 only and it needs a license key                                                                                                                                               |
| [Narrowing deferred by #148](security-review.md#clang-tidy) | 284                             | ![Fixed][fixed] message numbers above `INT_MAX`; ![Convention][convention] container sizes passed to int-indexed Qt APIs                                                                                                                       |

## Environment and tools

All analyzers ran in the headless Fedora 44
[dev container](../../CONTRIBUTING.md#building-outside-plasma) on aarch64, over
the 361 translation units under `src/` of the default RelWithDebInfo build
with every optional feature the image provides and tests off, the same build
the [security review](security-review.md) reads. clang-tidy and clazy ran at
`0ee6eda0`, `-fanalyzer` at `0ee6eda0` and again after the fixes, at
`4115bffb`.

| Tool             | Version | Scope                                                                                                    |
| ---------------- | ------- | -------------------------------------------------------------------------------------------------------- |
| clang-tidy       | 22.1.8  | Every `cppcoreguidelines-*` check, with headers under `src/` included                                    |
| clazy-standalone | 1.17    | The `level0` and `level1` checks, the levels clazy recommends for every Qt project; one process per unit |
| GCC `-fanalyzer` | 16.2.1  | Each unit in its own compiler process, limited to 3 GB of memory and 600 seconds                         |
| PVS-Studio       | —       | Not run; see [PVS-Studio](#pvs-studio)                                                                   |

## Conventions used to classify

The Core Guidelines assume plain C++ ownership and indexing. Qt and KDE code
follows conventions of its own, which several checks report wholesale. A
finding that follows one of these is marked ![Convention][convention]; new and
touched code should still follow the guideline where the convention allows.

- **Ownership through parents.** A `QObject` created with `new` and a parent,
  or deleted with `deleteLater()`, is owned by Qt's object tree. That is how
  Qt and KDE code meets I.11 and R.3 without `std::unique_ptr`. Raw `new`
  without a parent, outside a factory, needs a smart pointer.
- **Int-indexed models.** `QAbstractItemModel` rows, columns and most
  widget APIs take `int`. Converting a `qsizetype` container size to `int`
  (ES.46) is safe while the container stays below 2^31 entries, which local
  data does. Numbers that come from the network must be bounded where they
  are parsed, as message numbers now are.
- **Weak pointers.** A `QPointer` is checked before use when the object may
  go away. An object owned by the holder of the pointer, such as an IMAP task
  owned by its model, may use it unchecked.
- **Copying and sharing.** `QObject` subclasses cannot be copied, so C.21 has
  nothing to add for them. Qt containers are implicitly shared, so a range
  loop over a non-const container member uses `std::as_const` to avoid a
  detach, as clazy's `range-loop-detach` asks.
- **Generated members.** `Ui::` members are filled by `setupUi()`, not by the
  constructor's initializer list.
- **Bundled code.** Code under `3rdparty/` and `src/qwwsmtpclient` keeps its
  upstream form; only defects are changed there. Its 218 clang-tidy findings
  are not classified further.

Checks with more than 100 findings were classified by pattern, from the
findings of every source tree, and not read one by one.

## clang-tidy Core Guidelines checks

4245 findings outside bundled code, by check:

| Check                                     | Count | Guideline | Outcome                                                                                                                                                                                                                                 |
| ----------------------------------------- | ----- | --------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `owning-memory`                           | 917   | I.11, R.3 | ![Convention][convention] objects owned by a `QObject` parent or deleted with `deleteLater()`                                                                                                                                           |
| `avoid-unchecked-container-access`        | 808   | Bounds    | ![Convention][convention] `operator[]` on Qt containers, which asserts the index in debug builds; ![Limitation][limitation] the assertion compiles out in release builds                                                                |
| `avoid-magic-numbers`                     | 769   | ES.45     | ![Convention][convention] layout metrics in pixels and protocol constants that are named where they are defined                                                                                                                         |
| `special-member-functions`                | 290   | C.21      | ![Convention][convention] `QObject` subclasses, which cannot be copied, and interfaces used only through pointers                                                                                                                       |
| `narrowing-conversions`                   | 284   | ES.46     | ![Fixed][fixed] message numbers above `INT_MAX` ([`92abed7e`](#fixes)); ![Convention][convention] 181 `qsizetype` to `int`, 41 `uint` to `int` and 16 `qreal` to `float` conversions into int-indexed or float Qt APIs                  |
| `use-default-member-init`                 | 245   | C.48      | ![Fixed][fixed] members that could be read before they were assigned ([`6ec88701`](#fixes)); ![Convention][convention] the rest is style, applied to touched code                                                                       |
| `non-private-member-variables-in-classes` | 155   | C.9       | ![Convention][convention] data structures with helper functions, and `Ui::` forms                                                                                                                                                       |
| `pro-type-static-cast-downcast`           | 128   | C.146     | ![Convention][convention] tree items and events whose kind is checked before the cast                                                                                                                                                   |
| `pro-bounds-array-to-pointer-decay`       | 117   | Bounds.3  | ![False positive][false-positive] string literals and the file and function names that Qt's logging and assertion macros pass to C functions                                                                                            |
| `init-variables`                          | 92    | ES.20     | ![Fixed][fixed] all initialized in [#20](https://github.com/mikepadiernos/plasma-impresario/issues/20) ([`62e1404c`](#fixes)); each was read one by one, and every one is assigned on all paths before it is read, so none was a defect |
| `prefer-member-initializer`               | 87    | C.49      | ![Convention][convention] style, applied to touched code                                                                                                                                                                                |
| `use-enum-class`                          | 82    | Enum.3    | ![Convention][convention] item roles offset from `Qt::UserRole`, flags combined with `Q_DECLARE_FLAGS` and enums shared with the meta-object system                                                                                     |
| `avoid-c-arrays`                          | 66    | SL.con.1  | ![Convention][convention] constant lookup tables                                                                                                                                                                                        |
| `pro-type-const-cast`                     | 62    | ES.50     | ![Convention][convention] model items reached through the `const` index API of `QAbstractItemModel`                                                                                                                                     |
| `explicit-virtual-functions`              | 30    | C.128     | ![Fixed][fixed] every overriding function says `override` ([`fae5f793`](#fixes))                                                                                                                                                        |
| `pro-bounds-pointer-arithmetic`           | 29    | Bounds.1  | ![Convention][convention] byte-level parsing of `QByteArray` data; the parser's bounds were reviewed and fixed in [#148](security-review.md#bundled-code)                                                                               |
| `avoid-do-while`                          | 26    | ES.75     | ![Convention][convention] style                                                                                                                                                                                                         |
| `macro-usage`                             | 16    | ES.31     | ![Convention][convention] logging and forwarding macros inherited from Trojitá                                                                                                                                                          |
| `pro-bounds-constant-array-index`         | 12    | Bounds.2  | ![Convention][convention] lookup tables indexed by a byte                                                                                                                                                                               |
| `pro-type-reinterpret-cast`               | 12    | Type.1    | ![Verified][verified] the mailbox tree tags its parent pointer with the fetch state, and IMAP tasks compare a `QObject` pointer after `destroyed` without dereferencing it                                                              |
| `avoid-non-const-global-variables`        | 4     | I.2       | ![Convention][convention] the appearance manager's single instance, a stream version that could be `constexpr` and an icon table                                                                                                        |
| `avoid-const-or-ref-data-members`         | 4     | C.12      | ![False positive][false-positive] none of these types is assigned, which the compiler would refuse                                                                                                                                      |
| `pro-type-member-init`                    | 3     | Type.6    | ![False positive][false-positive] two `Ui::` members set by `setupUi()` and an aggregate                                                                                                                                                |
| `pro-type-union-access`                   | 3     | Type.7    | ![Verified][verified] the mailbox tree's tagged pointer                                                                                                                                                                                 |
| `misleading-capture-default-by-value`     | 2     | F.54      | ![False positive][false-positive] both lambdas already capture `[=, this]`                                                                                                                                                              |
| `rvalue-reference-param-not-moved`        | 1     | F.18      | ![False positive][false-positive] each part is moved on its own; reading the function found a real defect, [fixed](#fixes) in `b1d667e6`                                                                                                |
| `pro-type-cstyle-cast`                    | 1     | Type.4    | ![False positive][false-positive] the address book image is not `const`, so `bits()` detaches it before the write                                                                                                                       |

The narrowing conversions are the ones the security review
[deferred](security-review.md#clang-tidy) to this issue. It counted 297 under
the `bugprone-narrowing-conversions` alias at the earlier commit `489d43fd`,
2 of them in bundled code; at `0ee6eda0`, 284 remain outside bundled code.

## clazy

217 findings, no file left unchecked:

| Check                           | Count | Outcome                                                                                                                                             |
| ------------------------------- | ----- | --------------------------------------------------------------------------------------------------------------------------------------------------- |
| `range-loop-detach`             | 127   | ![Convention][convention] performance only: a loop over a shared container member may copy it; touched code uses `std::as_const`                    |
| `non-pod-global-static`         | 62    | ![Convention][convention] static strings and tables built at startup; the [startup benchmark](performance.md) measures their cost                   |
| `container-anti-pattern`        | 8     | ![Convention][convention] performance only: a temporary list of keys or values                                                                      |
| `strict-iterators`              | 6     | ![Convention][convention] the build defines `QT_STRICT_ITERATORS`, so a mixed comparison compiles only where it is valid                            |
| `connect-non-signal`            | 4     | ![False positive][false-positive] clazy cannot resolve a signal passed as a pointer-to-member variable in `Window.cpp`, and says so                 |
| `range-loop-reference`          | 2     | ![False positive][false-positive] the compose window copies recipients on purpose, and the colour scheme pair holds an enum and a shared string     |
| `qmap-with-pointer-key`         | 2     | ![Convention][convention] performance only, in the IMAP model                                                                                       |
| `fully-qualified-moc-types`     | 2     | ![Fixed][fixed] the outbox's `refused()` signal and the web view's colour scheme slot ([`8f2ab9c3`](#fixes))                                        |
| `use-static-qregularexpression` | 1     | ![Fixed][fixed] the folder colour parser compiles its expression once ([`8f2ab9c3`](#fixes))                                                        |
| `skipped-base-method`           | 1     | ![False positive][false-positive] `ColoredItemDelegate` skips `DensityDelegate::paint()` on purpose                                                 |
| `qproperty-without-notify`      | 1     | ![Convention][convention] `OneMessageModel::mainPartModelIndex` has no reader                                                                       |
| `const-signal-or-slot`          | 1     | ![Convention][convention] `Parser::lastSaslChallenge()` is a getter declared among the slots, and nothing invokes it through the meta-object system |

Before these counts were taken, clazy found the use after free in
`ImapException::what()` (`returning-data-from-temporary`), a detaching
temporary, an unused variable and a range built from two different temporaries;
all are [fixed](#fixes). clazy 1.17 itself aborted on `SettingsStore.cpp`
because of a UTF-16 literal inside `QColor::fromString()`; reading the colour
name first avoids the crash, and the unit is checked now.

## GCC static analyzer

The first run reported 60 warnings at 59 places; after the fixes, 58. All are
null-pointer or uninitialized-value reports:

| Finding                                                       | Count | Outcome                                                                                                                                                                            |
| ------------------------------------------------------------- | ----- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `null-argument` in `OAuth::Session`                           | 2     | ![Fixed][fixed] signing out twice, or signing in again before the stored secret was read, let a reply handler read another request's reply ([`7069f29e`, `4115bffb`](#fixes))      |
| `null-argument`, `null-dereference` on an IMAP task's `model` | 15    | ![Convention][convention] the model owns its tasks, so a task never outlives it                                                                                                    |
| `null-argument` after a checked `dynamic_cast`                | 2     | ![Convention][convention] `ExpungeMessagesTask` and `SortTask` assert the type with `Q_ASSERT`, which compiles out in this build                                                   |
| `null-argument` on a `QPointer` checked first                 | 6     | ![False positive][false-positive] in `Submission`, `MessageView`, `SearchTextFetcher` and three in `NextcloudConnectDialog`; the analyzer does not keep the result of the check    |
| `null-argument` on a pointer whose lifetime is guaranteed     | 7     | ![Convention][convention] the find bar's view, the one-panel widget's action, created in its constructor, and the download manager's combiner, deleted only later                  |
| `null-argument` in `FakeMSA`                                  | 1     | ![Convention][convention] a test double, whose tests create the fake before using it                                                                                               |
| `use-of-uninitialized-value`                                  | 27    | ![False positive][false-positive] 25 on exception paths through temporaries of Qt's inline code, such as `QString::toLower()`, and 2 inside `QHash` storage; none in project state |

14 units were not analyzed: GCC ran out of memory at the 3 GB limit, or
crashed at it, in `LocalMail/ImapSession`, `Jmap/SyncJob`,
`Imap/Parser/Response`, the IMAP model's `MailboxTree`, `MemoryCache`,
`Model`, `GroupingMsgListModel` and `ThreadingMsgListModel`,
`Cryptography/GpgMe++`, and the GUI's `MessageListWidget`, `SettingsDialog`,
`SettingsGroups`, `ThemeGroup` and `Window`. An earlier run without the limit
finished `Response.cpp` with no finding.

## PVS-Studio

![Limitation][limitation] PVS-Studio was not run. Its Linux packages are
built for x86-64 only, while the dev container runs on aarch64, and every
analysis needs a license key; the free licenses for open-source projects must
be requested by the maintainer. Running it on an x86-64 Fedora or Debian host
with such a license, against the same `compile_commands.json`, would complete
this review.

## Fixes

| Commit                                                                           | Change                                                                                                                                                    |
| -------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [`b0b3a2b7`](https://github.com/mikepadiernos/plasma-impresario/commit/b0b3a2b7) | The text of an IMAP parse error stays valid after `what()` returns; it read freed memory before                                                           |
| [`92abed7e`](https://github.com/mikepadiernos/plasma-impresario/commit/92abed7e) | Message numbers above `INT_MAX` are a parse error instead of negative rows                                                                                |
| [`6ec88701`](https://github.com/mikepadiernos/plasma-impresario/commit/6ec88701) | Members get default initializers, and plugin and settings page interfaces get virtual destructors                                                         |
| [`9843ca03`](https://github.com/mikepadiernos/plasma-impresario/commit/9843ca03) | A detaching temporary, an unused variable and a range over two temporaries are gone                                                                       |
| [`1f0502f4`](https://github.com/mikepadiernos/plasma-impresario/commit/1f0502f4) | `guideline-checks.sh` runs clang-tidy's Core Guidelines checks and clazy                                                                                  |
| [`11b81283`](https://github.com/mikepadiernos/plasma-impresario/commit/11b81283) | The settings store no longer crashes clazy                                                                                                                |
| [`b1d667e6`](https://github.com/mikepadiernos/plasma-impresario/commit/b1d667e6) | Inserting message parts announces the rows it inserts, not one more                                                                                       |
| [`7069f29e`](https://github.com/mikepadiernos/plasma-impresario/commit/7069f29e) | Signing out twice revokes the grant once instead of crashing                                                                                              |
| [`4115bffb`](https://github.com/mikepadiernos/plasma-impresario/commit/4115bffb) | A cancelled OAuth sign-in cannot exchange its code for a newer one                                                                                        |
| [`fae5f793`](https://github.com/mikepadiernos/plasma-impresario/commit/fae5f793) | Every overriding function says `override`                                                                                                                 |
| [`cbe99f8e`](https://github.com/mikepadiernos/plasma-impresario/commit/cbe99f8e) | `guideline-checks.sh` runs GCC's `-fanalyzer` on request                                                                                                  |
| [`62e1404c`](https://github.com/mikepadiernos/plasma-impresario/commit/62e1404c) | The 92 locals `init-variables` reported get an initial value, in [#20](https://github.com/mikepadiernos/plasma-impresario/issues/20); no behavior changes |
| [`8f2ab9c3`](https://github.com/mikepadiernos/plasma-impresario/commit/8f2ab9c3) | moc argument types are fully qualified, and a folder colour expression is compiled once                                                                   |

Each defect fix has a regression test: `test_Imap_LowLevelParser` for
`what()`, `test_Imap_Parser_parse` for message numbers,
`test_Cryptography_MessageModel` for the inserted rows, and `test_OAuth` for
both sign-in races. The `what()` and cancelled sign-in tests were confirmed to
fail without their fixes.

## Analyzer limitations

- ![Limitation][limitation] **One configuration.** Every analyzer read one
  RelWithDebInfo build with GCC's flags, on aarch64, with tests off.
  `Q_ASSERT` compiles out there, so paths it rules out in debug builds are
  analyzed as reachable; test code and code behind other build options was
  not analyzed.
- ![Limitation][limitation] **clang-tidy** checks only `src/` and the headers
  under it. Its Core Guidelines checks do not know Qt's object tree, implicit
  sharing or int-indexed APIs, which is why most findings are conventions.
- ![Limitation][limitation] **clazy** cannot resolve a signal held in a
  pointer-to-member variable, and version 1.17 aborts on a UTF-16 literal
  inside `QColor::fromString()`; the crash should be reported to
  [KDE's bug tracker](https://bugs.kde.org/) with the minimal case
  `QColor::fromString(u"#ff0000")`.
- ![Limitation][limitation] **GCC `-fanalyzer`** is experimental for C++. It
  does not keep the result of a `QPointer` check, it reports exception paths
  through inline Qt code, and it could not analyze 14 of the 361 units within
  3 GB of memory, including the IMAP model and the main window.
- ![Limitation][limitation] **PVS-Studio** was [not run](#pvs-studio).
- ![Limitation][limitation] **Sampling.** Checks with more than 100 findings
  were classified by pattern; a defect that looks like a convention can hide
  among them.

## Residual risks

- **Unanalyzed units.** The units `-fanalyzer` could not finish hold the
  IMAP model, the threading and grouping proxies and the main window, the
  code with the most state. Recommendation: rerun them on a host with 8 GB or
  more per job, with `PLASMA_GUIDELINE_FANALYZER_MEMORY` raised.
- **Uninitialized locals.** The 92 `init-variables` findings were initialized
  in [#20](https://github.com/mikepadiernos/plasma-impresario/issues/20), and a rerun of the check reports none outside bundled code.
  The 17 in bundled code are left as they are upstream. New locals are caught
  only when someone reruns the script.
- **No continuous run.** No hosted CI runs these checks, so new findings
  appear only when someone runs the script.

## How to repeat

```bash
# clang-tidy Core Guidelines checks and clazy; reports in build-guideline-checks
tools/dev-container/run.sh sh tools/dev-container/guideline-checks.sh

# The same with GCC's static analyzer, which takes about 11 minutes with two jobs
PLASMA_GUIDELINE_FANALYZER=1 PLASMA_GUIDELINE_JOBS=2 \
    tools/dev-container/run.sh sh tools/dev-container/guideline-checks.sh
```

The script builds the default configuration in `build-security`, fails only
when an analyzer cannot run, and lists findings per check and per source tree
for review. `PLASMA_GUIDELINE_JOBS` sets the jobs (3; use 2 on a VM with
little memory), `PLASMA_GUIDELINE_TIDY=0` and `PLASMA_GUIDELINE_CLAZY=0` skip
an analyzer, `PLASMA_GUIDELINE_CLAZY_CHECKS` replaces clazy's check list, and
`PLASMA_GUIDELINE_FANALYZER_MEMORY` and `PLASMA_GUIDELINE_FANALYZER_TIMEOUT`
set the analyzer's limits per unit. Units it could not finish are in
`build-guideline-checks/fanalyzer-incomplete.txt`.

[badge-issue]: https://img.shields.io/badge/%23483-Completed-2da44e
[badge-date]: https://img.shields.io/badge/recorded-2026--12--01-1d99f3
[badge-pvs]: https://img.shields.io/badge/PVS--Studio-not_run-6e7781
[convention]: https://img.shields.io/badge/Convention-0969da
[false-positive]: https://img.shields.io/badge/False_positive-57606a
[fixed]: https://img.shields.io/badge/Fixed-1a7f37
[limitation]: https://img.shields.io/badge/Limitation-bc4c00
[verified]: https://img.shields.io/badge/Verified-1a7f37
