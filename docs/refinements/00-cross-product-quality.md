# Cross-product quality refinement

**[Documentation](../README.md)** ·
**[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Refinements](README.md)** ·
**[Next: Shell and interaction](01-shell-and-interaction.md)**

This page is the source of truth for the M13.01 plan: its goal, acceptance
criteria and current baseline. The [roadmap](../ROADMAP.md#m13-refinements)
owns the item list and the
[project board](https://github.com/users/mikepadiernos/projects/4) owns status;
statuses are as of 2026-11-29.

Legend: ![Backlog][backlog] on the project board, not started

| Roadmap subsection                                             | Parent issue                                                        | Board               | Items         |
| -------------------------------------------------------------- | ------------------------------------------------------------------- | ------------------- | ------------- |
| [M13.01: Cross-product quality](../ROADMAP.md#m13-refinements) | [#60](https://github.com/mikepadiernos/plasma-impresario/issues/60) | ![Backlog][backlog] | 13, none done |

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

No M13.01 work has started. The quality tooling it builds on:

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

Every issue below is open and in the board's Backlog. A dash marks a
refinement recorded only in this plan, not on the roadmap.

| Refinement                                                                                                                                                                                   | Issue                                                                 |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------- |
| Review end-to-end mail and available productivity workflows and prioritize remaining friction                                                                                                | [#16](https://github.com/mikepadiernos/plasma-impresario/issues/16)   |
| Refine cross-feature usability, accessibility, keyboard navigation, and visual consistency                                                                                                   | [#17](https://github.com/mikepadiernos/plasma-impresario/issues/17)   |
| Tune performance, reliability, and resource usage across realistic workloads                                                                                                                 | [#18](https://github.com/mikepadiernos/plasma-impresario/issues/18)   |
| Validate provider, desktop, Nextcloud, and any available Plasma Opus integration behavior together                                                                                           | [#19](https://github.com/mikepadiernos/plasma-impresario/issues/19)   |
| Resolve refinement findings and document remaining limitations and acceptance results                                                                                                        | [#20](https://github.com/mikepadiernos/plasma-impresario/issues/20)   |
| Compare supported workflows with the inspiration principles and prioritize gaps without assuming feature parity                                                                              | [#142](https://github.com/mikepadiernos/plasma-impresario/issues/142) |
| Record reproducible acceptance results and regression coverage for each refinement area                                                                                                      | [#143](https://github.com/mikepadiernos/plasma-impresario/issues/143) |
| Inventory implemented workflows and map their entry points to automated or reproducible manual checks                                                                                        | [#144](https://github.com/mikepadiernos/plasma-impresario/issues/144) |
| Benchmark cold and warm startup, first interactive window, and settings readiness; record the environment and compare improvements against the baseline                                      | [#145](https://github.com/mikepadiernos/plasma-impresario/issues/145) |
| Exercise successful operations, cancellation, partial failure, recovery, and persistence with isolated test data and synthetic credentials                                                   | [#146](https://github.com/mikepadiernos/plasma-impresario/issues/146) |
| Review accessibility, translations, display scaling, optional dependencies, and representative desktop configurations; record environments not tested                                        | [#147](https://github.com/mikepadiernos/plasma-impresario/issues/147) |
| Run suitable static analysis and dependency checks and document security findings and residual risks without claiming testing proves security                                                | [#148](https://github.com/mikepadiernos/plasma-impresario/issues/148) |
| Use C++ Core Guidelines and KDE/Qt conventions for findings; evaluate open static analyzers and PVS-Studio only where licensing and host support allow, and report every analyzer limitation | [#483](https://github.com/mikepadiernos/plasma-impresario/issues/483) |
| Establish reproducible formatting, warning, test coverage, and dynamic-analysis commands                                                                                                     | —                                                                     |
| Use AddressSanitizer and UndefinedBehaviorSanitizer for supported desktop configurations                                                                                                     | —                                                                     |
| Use ThreadSanitizer for targeted concurrency investigations where practical                                                                                                                  | —                                                                     |

## Related caveats and issues

| Caveat                                                                     | Issue                                                                 | Board               |
| -------------------------------------------------------------------------- | --------------------------------------------------------------------- | ------------------- |
| [Performance and resource use](../CAVEATS.md#performance-and-resource-use) | [#506](https://github.com/mikepadiernos/plasma-impresario/issues/506) | ![Backlog][backlog] |
| [Sanitizers and data races](../CAVEATS.md#sanitizers-and-data-races)       | [#507](https://github.com/mikepadiernos/plasma-impresario/issues/507) | ![Backlog][backlog] |
| [Release gate scope](../CAVEATS.md#release-gate-scope)                     | [#511](https://github.com/mikepadiernos/plasma-impresario/issues/511) | ![Backlog][backlog] |
| [Accessibility and theming](../CAVEATS.md#accessibility-and-theming)       | [#472](https://github.com/mikepadiernos/plasma-impresario/issues/472) | ![Backlog][backlog] |

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[defined]: https://img.shields.io/badge/Defined-57606a
