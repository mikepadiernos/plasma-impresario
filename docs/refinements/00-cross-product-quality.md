# Cross-product quality refinement

**[Documentation](../README.md)** ·
**[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Refinements](README.md)** ·
**[Next: Shell and interaction](01-shell-and-interaction.md)**

This page is the source of truth for the M13.01 plan: its goal, acceptance
criteria and current baseline. The [roadmap](../ROADMAP.md#m13-refinements)
owns the item list and the
[project board](https://github.com/users/mikepadiernos/projects/4) owns status;
statuses are as of 2026-12-01.

Legend: ![Backlog][backlog] on the project board, not started ·
![Defined][defined] planned for this subsection · ![Development][development]
being worked on · ![Review][review] implemented, awaiting the next item ·
![Completed][completed] finished and closed

| Roadmap subsection                                             | Parent issue                                                        | Board                       | Items                         |
| -------------------------------------------------------------- | ------------------------------------------------------------------- | --------------------------- | ----------------------------- |
| [M13.01: Cross-product quality](../ROADMAP.md#m13-refinements) | [#60](https://github.com/mikepadiernos/plasma-impresario/issues/60) | ![Development][development] | 13, 11 completed, 1 in review |

## Goal

Set one product-level quality bar for every mail workflow and companion
service, and measure it with realistic workloads and reproducible acceptance
results rather than with build and smoke-test success.

## Acceptance criteria

- The product feels coherent across the entire desktop workflow, not just in
  isolated features.
- Cross-feature friction is reduced and comparable across primary mail tasks.
- Quality is measured through realistic workloads, not just compile and smoke
  test success.
- Remaining limitations are documented with clear acceptance and validation
  notes.
- The app remains honest about what has and has not been verified across
  environments.

## Current baseline

M13.01 started on 2026-11-30; [results](#results) are recorded below as
each item is finished, and the [acceptance map](acceptance.md) holds the latest
test results of every refinement area. The quality tooling it builds on:

- **Tests:** the QtTest suites run offscreen through `ctest` with
  `QT_QPA_PLATFORM=offscreen`. Opt-in live IMAP tests run against a disposable
  Dovecot server (`tools/dev-container/live-imap-accounts.sh`).
- **Sanitizers:** the `IMPRESARIO_SANITIZERS` CMake option builds with
  AddressSanitizer and UndefinedBehaviorSanitizer, and both test sets have run
  under them with the suppressions in `tests/`
  ([sanitizer runs](../quality/sanitizers.md)). The option also accepts
  `thread`, and `tests/tsan.supp` exists, but
  [ThreadSanitizer has not been run](../quality/sanitizers.md#threadsanitizer).
- **Earlier milestone records:** workload measurements in
  [Performance and resource use](../quality/performance.md), the M11
  [accessibility audit](../quality/accessibility.md),
  [end-to-end workflow coverage](../quality/e2e-coverage.md) and the
  [release gate](../quality/release-gate.md).

Nothing has been checked in a real Plasma session; that is
[M14: Real Plasma session verification](../ROADMAP.md#m14-real-plasma-session-verification)
([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319),
![Defined][defined]).

## Refinements

Every issue below is open except
[#16](https://github.com/mikepadiernos/plasma-impresario/issues/16), [#17](https://github.com/mikepadiernos/plasma-impresario/issues/17), [#18](https://github.com/mikepadiernos/plasma-impresario/issues/18), [#19](https://github.com/mikepadiernos/plasma-impresario/issues/19), [#143](https://github.com/mikepadiernos/plasma-impresario/issues/143), [#144](https://github.com/mikepadiernos/plasma-impresario/issues/144),
[#145](https://github.com/mikepadiernos/plasma-impresario/issues/145), [#146](https://github.com/mikepadiernos/plasma-impresario/issues/146), [#147](https://github.com/mikepadiernos/plasma-impresario/issues/147), [#148](https://github.com/mikepadiernos/plasma-impresario/issues/148) and [#483](https://github.com/mikepadiernos/plasma-impresario/issues/483). A dash marks a refinement recorded only in this plan, not on the roadmap.

| Refinement                                                                                                                                                                                   | Issue                                                                 | Board                   |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------- | ----------------------- |
| Review end-to-end mail and available productivity workflows and prioritize remaining friction                                                                                                | [#16](https://github.com/mikepadiernos/plasma-impresario/issues/16)   | ![Completed][completed] |
| Refine cross-feature usability, accessibility, keyboard navigation, and visual consistency                                                                                                   | [#17](https://github.com/mikepadiernos/plasma-impresario/issues/17)   | ![Completed][completed] |
| Tune performance, reliability, and resource usage across realistic workloads                                                                                                                 | [#18](https://github.com/mikepadiernos/plasma-impresario/issues/18)   | ![Completed][completed] |
| Validate provider, desktop, Nextcloud, and any available Plasma Opus integration behavior together                                                                                           | [#19](https://github.com/mikepadiernos/plasma-impresario/issues/19)   | ![Completed][completed] |
| Resolve refinement findings and document remaining limitations and acceptance results                                                                                                        | [#20](https://github.com/mikepadiernos/plasma-impresario/issues/20)   | ![Defined][defined]     |
| Compare supported workflows with the inspiration principles and prioritize gaps without assuming feature parity                                                                              | [#142](https://github.com/mikepadiernos/plasma-impresario/issues/142) | ![Review][review]       |
| Record reproducible acceptance results and regression coverage for each refinement area                                                                                                      | [#143](https://github.com/mikepadiernos/plasma-impresario/issues/143) | ![Completed][completed] |
| Inventory implemented workflows and map their entry points to automated or reproducible manual checks                                                                                        | [#144](https://github.com/mikepadiernos/plasma-impresario/issues/144) | ![Completed][completed] |
| Benchmark cold and warm startup, first interactive window, and settings readiness; record the environment and compare improvements against the baseline                                      | [#145](https://github.com/mikepadiernos/plasma-impresario/issues/145) | ![Completed][completed] |
| Exercise successful operations, cancellation, partial failure, recovery, and persistence with isolated test data and synthetic credentials                                                   | [#146](https://github.com/mikepadiernos/plasma-impresario/issues/146) | ![Completed][completed] |
| Review accessibility, translations, display scaling, optional dependencies, and representative desktop configurations; record environments not tested                                        | [#147](https://github.com/mikepadiernos/plasma-impresario/issues/147) | ![Completed][completed] |
| Run suitable static analysis and dependency checks and document security findings and residual risks without claiming testing proves security                                                | [#148](https://github.com/mikepadiernos/plasma-impresario/issues/148) | ![Completed][completed] |
| Use C++ Core Guidelines and KDE/Qt conventions for findings; evaluate open static analyzers and PVS-Studio only where licensing and host support allow, and report every analyzer limitation | [#483](https://github.com/mikepadiernos/plasma-impresario/issues/483) | ![Completed][completed] |
| Establish reproducible formatting, warning, test coverage, and dynamic-analysis commands                                                                                                     | —                                                                     | —                       |
| Use AddressSanitizer and UndefinedBehaviorSanitizer for supported desktop configurations                                                                                                     | —                                                                     | —                       |
| Use ThreadSanitizer for targeted concurrency investigations where practical                                                                                                                  | —                                                                     | —                       |

## Results

### Workflow inventory

[#144](https://github.com/mikepadiernos/plasma-impresario/issues/144):
the [workflow inventory](../quality/workflow-inventory.md) lists all 157 entry points,
from 89 menu-bar rows to 20 D-Bus methods, with the strongest check for each:

| Depth  | Rows | Meaning                                                   |
| ------ | ---- | --------------------------------------------------------- |
| Run    | 105  | A check starts the workflow from this entry point         |
| Logic  | 37   | A check runs the code behind it, not from the entry point |
| State  | 8    | A check verifies only presence, enabled state or shortcut |
| Manual | 7    | Only one of 14 reproducible manual checks covers it       |

`test_WorkflowInventory` fails when a menu item, off-menu shortcut action,
command-line option or D-Bus method has no row, when a row is stale, or when a
named test slot, ctest entry, desktop scenario or manual check does not exist. The
inventory's [gaps](../quality/workflow-inventory.md#gaps) are the starting list for
[#143](https://github.com/mikepadiernos/plasma-impresario/issues/143).

### Acceptance and regression map

[#143](https://github.com/mikepadiernos/plasma-impresario/issues/143):
the [acceptance map](acceptance.md) assigns each of the 267 ctest entries to
one of the eleven refinement areas, gives each area a `ctest -R` command and
its live checks, and records the latest results. On 2026-11-30, 263 of the 266
entries run passed; the 3 failures are the open bugs
[#539](https://github.com/mikepadiernos/plasma-impresario/issues/539),
[#540](https://github.com/mikepadiernos/plasma-impresario/issues/540) and
[#541](https://github.com/mikepadiernos/plasma-impresario/issues/541), and
`test_Cryptography_PGP` is left out in the container. Every live script and
the 9 desktop scenarios passed; `test_LiveImap` was not run, because it has no
script.

`test_AcceptanceMap` fails when a ctest entry belongs to no area or to more
than one, so new tests have to be placed in an area.

### Startup benchmark

[#145](https://github.com/mikepadiernos/plasma-impresario/issues/145):
`tools/benchmark-startup.py` starts the application offscreen with an isolated
profile, reads the timing marks it writes when `IMPRESARIO_STARTUP_TRACE` is
set, and reports cold and warm starts, the first responding window and the
settings dialog opened twice. The [baseline](../quality/performance.md#startup) of
2026-11-30, medians of 10 runs:

| Measurement                   | Debug, cold | Debug, warm | Release, cold | Release, warm |
| ----------------------------- | ----------- | ----------- | ------------- | ------------- |
| Process start to window ready | 446 ms      | 420 ms      | 451 ms        | 415 ms        |
| Settings, first open          | 30 ms       | 31 ms       | 30 ms         | 31 ms         |
| Settings, second open         | 21 ms       | 21 ms       | 21 ms         | 21 ms         |

About 235 ms of each start passes before `main()`, mostly loading
QtWebEngine; that is now a
[performance limitation](../CAVEATS.md#performance-and-resource-use).
`test_StartupBenchmark` runs one cold and one warm start in the suite, and
`--budgets` fails a run over the [startup budgets](../quality/performance.md#budgets).
No improvement was made against the baseline: the settings dialog is already
fast, and deferring QtWebEngine is a design change.

### Mail operation outcomes

[#146](https://github.com/mikepadiernos/plasma-impresario/issues/146):
the [mail operation outcomes](../quality/operations-coverage.md) page maps each
operation that changes mail to the tests of its success, cancellation, partial
failure, failure, recovery and persistence, and ranks the
[gaps](../quality/operations-coverage.md#gaps) left. Testing found and fixed three bugs:

- A move whose removal the server refused was shown as done, and Retry would
  have copied the messages twice; flags shown before the server's answer are
  now also rolled back when it refuses them.
- A refusal or crash of the sendmail command was reported twice, and a command
  that ended without reading the message counted as sent. This caused the
  intermittent `test_LiveImapCompose` failures.
- Replying just before the window closed could crash.

Two test slots that existed without a ctest entry now run.
`tools/check-test-isolation.py` runs the suite with an empty home folder and
logs every connection: no test writes outside `~/.qttest` or connects beyond
loopback, after `test_PlasmaWidgetViews` stopped writing its QML cache into
`~/.cache`. The check needs Linux, so it runs in the development container.

### Performance tuning

[#18](https://github.com/mikepadiernos/plasma-impresario/issues/18): removing messages no longer renumbers every later message at
once. A removal records where row numbers may be out of date and the list
renumbers when a row is next asked for, and a `VANISHED` response removes each
run of adjacent messages at once. One `VANISHED` range of 10,000 of 50,000
messages now takes about 2 ms instead of 444 ms, and another client removing
10,000 of 50,000 messages on the live server takes about 0.1 s in the window
instead of 6.2 s. The [removals](../quality/performance.md#removals) section has the
measurements; scattered removals in one response remain a
[limitation](../CAVEATS.md#performance-and-resource-use). The
`scattered-vanished` workload covers that worst case, and every workload now
uses the 250 ms pass budget.

### Environments and configurations

[#147](https://github.com/mikepadiernos/plasma-impresario/issues/147): the
[environments](../quality/environments.md) page records which configurations were
checked, how, and which were not. All checks ran in containers, offscreen.

- **Accessibility.** The audit passes at six scale factors and right to left;
  one test that assumed left-to-right arrow keys now uses the mirrored keys.
- **Translations.** The inherited `tr()` catalogs cover at most 59% of their
  strings and the newer `i18n()` strings have no catalog, so translated
  locales show a mixed interface; this stays an
  [accessibility limitation](../CAVEATS.md#accessibility-and-theming).
- **Display scaling.** `test_LayoutReadability` now also runs at device pixel
  ratios 1.25 and 1.5; the test could not express fractional ratios before.
- **Optional dependencies.** The build with every optional feature off, Qt
  WebEngine included, did not link and lacked five message navigation
  actions; it links, the actions work from the list, and 254 of 256 entries
  pass.
- **Distributions.** The installer's package names resolve on Fedora 44,
  Debian sid, Ubuntu 26.04, openSUSE Tumbleweed and Arch. Fedora's
  `zlib-devel` provide, Debian's QtKeychain name and the unmapped Debian and
  openSUSE packages were fixed. Ubuntu 26.04 ships KDE Frameworks 6.24, below
  the 6.26 minimum.

Screen readers, high contrast, X11 and full builds outside Fedora are
[not tested](../quality/environments.md#environments-not-tested); real sessions are M14.

### Security review

[#148](https://github.com/mikepadiernos/plasma-impresario/issues/148): the
[security review](../quality/security-review.md) records the static analysis, binary
hardening, dependency and secret checks, and the risks that remain. The checks
find some classes of defects; they do not show that the app is secure.

- **Binary hardening.** Builds outside a distribution package had no
  position-independent executables, stack protector, full RELRO or
  `_FORTIFY_SOURCE`. The `IMPRESARIO_HARDENING` CMake option, on by default,
  adds them, and all six ELF files of a default build pass
  `tools/dev-container/security-checks.sh`.
- **Bundled IMAP code.** The codecs read past their input, and a literal size
  that did not fit the parsed line could move the parser backward; both are
  fixed, with regression tests that fail without the fix.
- **Analyzers.** The Debug clang-tidy pass found 2 defects behind 5 findings,
  and cppcheck 5 members without safe defaults; all are fixed. The 297
  narrowing conversions clang-tidy reports were deferred to
  [#483](https://github.com/mikepadiernos/plasma-impresario/issues/483) and are
  now [classified](#static-analysis-conventions), and all 94 flawfinder
  findings are false positives.
- **Dependencies and secrets.** Every version is at or above its minimum and no
  Fedora advisory is pending for a direct dependency; Mimetic's latest release
  is several years old. The only key in the repository is a synthetic test key.

Message data in panel tooltips and status banners is now plain text, but 136
other tooltip sites were not audited, and nothing was fuzzed; see the
[residual risks](../quality/security-review.md#residual-risks).

### Static analysis conventions

[#483](https://github.com/mikepadiernos/plasma-impresario/issues/483): the
[static analysis classification](../quality/static-analysis.md) sorts the
findings of clang-tidy's Core Guidelines checks, clazy and GCC's `-fanalyzer`
into fixed defects, KDE and Qt conventions the checks do not model, false
positives and deferred work. A clean report does not show that the code is
correct.

- **Defects.** An IMAP parse error's text read freed memory, message numbers
  above `INT_MAX` became negative rows, inserting message parts announced one
  row too many, and two OAuth races let a reply handler read another request's
  reply. All are fixed, each with a regression test.
- **Conventions.** Most findings are `QObject` parent ownership, int-indexed
  Qt models, layout metrics and implicitly shared containers; the page lists
  each convention and when new code should still follow the guideline.
- **Tooling.** `tools/dev-container/guideline-checks.sh` reruns the checks,
  and `PLASMA_GUIDELINE_FANALYZER=1` adds GCC's analyzer.
- **Limitations.** PVS-Studio was not run: it has no aarch64 package and needs
  a license key. `-fanalyzer` could not finish 14 of 361 units within 3 GB,
  including the IMAP model and the main window. The 92 uninitialized locals
  were initialized in
  [#20](https://github.com/mikepadiernos/plasma-impresario/issues/20); none was
  read before it was assigned.

### Usability and accessibility consistency

[#17](https://github.com/mikepadiernos/plasma-impresario/issues/17): the
[accessibility audit](../quality/accessibility.md) now covers what the M11 pass
left out: shortcuts of actions disabled at startup, account settings of every
protocol, and the reader and panels filled with live mail. All checks run
offscreen in the development container; Orca and a Plasma session remain M14.

- **Account settings.** Seven controls of an IMAP account's settings had no
  name, among them the idle renewal and refresh fields, the account icon, the
  identity list and its move buttons; the Outgoing page's **Use IMAP
  Credentials** box had none either. All are named, and the POP3 and JMAP pages
  pass unchanged.
- **Live mail.** With a message open and every panel filled from the synthetic
  Dovecot server, each attachment's icon button and the reader's overflow
  button had no name. They are named after the file and **More Actions**, and
  the main toolbar's overflow button gets the same name.
- **Shortcuts.** No two actions share a window-wide sequence, including the 33
  that are disabled until a folder is open or a message is selected.
- **Protocol log.** Source labels were inserted as HTML; they are now shown as
  text, with a test that fails without the fix.

Password and certificate prompts are not audited, and small icons from
sources other than the theme are still not converted to symbolic ones; both
stay in the [accessibility caveat](../CAVEATS.md#accessibility-and-theming).

### Integration validation

[#19](https://github.com/mikepadiernos/plasma-impresario/issues/19): the
[combined integration validation](../quality/integration-validation.md) ran
the IMAP panels, POP3, JMAP and Nextcloud live checks, the ten desktop
scenarios and the Plasma Opus theme and keymap exchange against one build. All
23 live slots, the 10 scenarios and the 8 exchange slots passed. Real
providers, KWallet, a Plasma session and a running Plasma Opus remain
[M14](../quality/integration-validation.md#what-remains-for-m14).

### Workflow friction

[#16](https://github.com/mikepadiernos/plasma-impresario/issues/16): the
[workflow friction review](../quality/workflow-friction.md) maps each frequent
task to its menu, shortcut, toolbar, context menu and reader bar entries and
to how it is taken back, then ranks what is left.

- **Fixed.** **Message › Undo Move** (<kbd>Ctrl</kbd>+<kbd>Z</kbd>) presses the
  move notice's **Undo** from the keyboard, so a move no longer has to be undone
  with the mouse before the notice hides. The open message's row in the list
  menu starts with Reply by Guess, Reply to All and Forward. Since
  [#20](https://github.com/mikepadiernos/plasma-impresario/issues/20),
  **Open message in New Window…** is in the **Message** menu and the list menu.
- **Open.** Context menus bound to the clicked rows
  ([#168](https://github.com/mikepadiernos/plasma-impresario/issues/168)), undo
  that does not depend on COPYUID
  ([#383](https://github.com/mikepadiernos/plasma-impresario/issues/383)), the
  same quick actions for single and bulk selections
  ([#165](https://github.com/mikepadiernos/plasma-impresario/issues/165)), and
  smaller gaps: no **Edit** or **Go** menu, a four-key **Reply to All**, and
  no printing.

### Inspiration gaps

[#142](https://github.com/mikepadiernos/plasma-impresario/issues/142): the
[inspiration gap review](../quality/inspiration-gaps.md) checks 43 principles
from the [inspirations](../philosophy/inspirations.md) against the code on this
branch: 29 are met, 6 partly met, 5 covered by open roadmap items and 3 not
covered. No gap blocks a frequent task.

- **Highest.** Undo that does not depend on COPYUID
  ([#383](https://github.com/mikepadiernos/plasma-impresario/issues/383)), a
  sign-in check before an account is saved
  ([#382](https://github.com/mikepadiernos/plasma-impresario/issues/382)), and
  testable rules with per-message batch results
  ([#179](https://github.com/mikepadiernos/plasma-impresario/issues/179),
  [#166](https://github.com/mikepadiernos/plasma-impresario/issues/166),
  [#169](https://github.com/mikepadiernos/plasma-impresario/issues/169)).
- **Candidates without a roadmap item.** Row actions for archive, move and
  delete, a new-mail mark, back and forward history, a command palette,
  snoozing and reminders, and templates. They are recorded, not promised.

### Remaining limitations and final results

[#20](https://github.com/mikepadiernos/plasma-impresario/issues/20) closes M13.01. It resolved the findings the earlier
items left to it and records what remains.

- **Resolved.** The 92 locals clang-tidy's `init-variables` reported are
  initialized; each was read first, and none was a defect
  ([static analysis](../quality/static-analysis.md#clang-tidy-core-guidelines-checks)).
  **Open message in New Window…** is in the **Message** menu and the list
  menu instead of only on <kbd>Ctrl</kbd>+<kbd>Return</kbd>
  ([workflow friction](../quality/workflow-friction.md#fixed-in-this-review)).
  Wiring the menu items found that the models are set up before the actions
  exist, so the action now refreshes its state once it is created.
- **Final results.** On `c51a33bc`, the offscreen run passed 267 of the 270
  entries it ran, and every live check, the 10 desktop scenarios and the
  Plasma Opus exchange passed
  ([latest results](acceptance.md#latest-results)). The three failures are open
  bugs [#539](https://github.com/mikepadiernos/plasma-impresario/issues/539), [#540](https://github.com/mikepadiernos/plasma-impresario/issues/540) and [#541](https://github.com/mikepadiernos/plasma-impresario/issues/541); `test_Cryptography_PGP` is left out of
  the run, as recorded in the [acceptance map](acceptance.md).
- **Not verified.** Nothing was checked in a real Plasma session, with Breeze,
  KWin, KWallet, real providers or a running Plasma Opus; that is
  [M14](../ROADMAP.md#m14-real-plasma-session-verification) ([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319)).
- **Open friction and gaps.** Context menus bound to the clicked rows
  ([#168](https://github.com/mikepadiernos/plasma-impresario/issues/168)), undo without COPYUID ([#383](https://github.com/mikepadiernos/plasma-impresario/issues/383)), the same quick actions for
  single and bulk selections ([#165](https://github.com/mikepadiernos/plasma-impresario/issues/165)), no **Edit** or **Go** menu
  ([#149](https://github.com/mikepadiernos/plasma-impresario/issues/149)), and no printing or copying from the list. The ten
  [inspiration gaps](../quality/inspiration-gaps.md) are ranked; none blocks a
  frequent task.
- **Analysis.** `-fanalyzer` could not finish 14 units within 3 GB,
  PVS-Studio was not run, ThreadSanitizer has not been run ([#507](https://github.com/mikepadiernos/plasma-impresario/issues/507)), and no
  hosted CI runs these checks
  ([residual risks](../quality/static-analysis.md#residual-risks)).

## Related caveats and issues

| Caveat                                                                     | Issue                                                                 | Board               |
| -------------------------------------------------------------------------- | --------------------------------------------------------------------- | ------------------- |
| [Performance and resource use](../CAVEATS.md#performance-and-resource-use) | [#506](https://github.com/mikepadiernos/plasma-impresario/issues/506) | ![Backlog][backlog] |
| [Sanitizers and data races](../CAVEATS.md#sanitizers-and-data-races)       | [#507](https://github.com/mikepadiernos/plasma-impresario/issues/507) | ![Backlog][backlog] |
| [Release gate scope](../CAVEATS.md#release-gate-scope)                     | [#511](https://github.com/mikepadiernos/plasma-impresario/issues/511) | ![Backlog][backlog] |
| [Accessibility and theming](../CAVEATS.md#accessibility-and-theming)       | [#472](https://github.com/mikepadiernos/plasma-impresario/issues/472) | ![Backlog][backlog] |

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[defined]: https://img.shields.io/badge/Defined-57606a
[development]: https://img.shields.io/badge/Development-9a6700
[review]: https://img.shields.io/badge/Review-2f81f7
[completed]: https://img.shields.io/badge/Completed-2da44e
