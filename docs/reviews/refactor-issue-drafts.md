# Refactor issues

**[Documentation](../README.md)** · **[Refactor plan](refactor-plan.md)** ·
**[Roadmap](../ROADMAP.md)** · **[Pending tasks](../TODO.md)** ·
**[Caveats](../CAVEATS.md)** · **[Edge cases](../EDGE.md)**

This page indexes the GitHub issues created from the
[refactor plan](refactor-plan.md). The issues are the source of truth for
scope, acceptance criteria, status and progress comments; this page only
points to them.

As of 2026-11-29, every issue below has the `enhancement` label and is open
except #519 and #520.
The tracking issue is in ![Development][development], Phases 1 and 2 are
![Merged][merged] and closed, and the other phases are in ![Defined][defined]
on the
[project board](https://github.com/users/mikepadiernos/projects/4).

**Legend:** ![Merged][merged] ![Development][development] ![Defined][defined]
board status

> [!NOTE]
> This file used to hold copy-and-paste drafts of the issue bodies, recorded on
> 2026-11-28. The issues were created from them the same day, so the drafts
> were dropped; the issue bodies are current. Creation history is in
> [TODO](../TODO.md#refactor-issue-creation-and-board-setup).

## Issues

| Phase    | Issue                                                                 | Title                                                                                                  | Board                       | Plan section                                                                  |
| -------- | --------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------ | --------------------------- | ----------------------------------------------------------------------------- |
| Tracking | [#518](https://github.com/mikepadiernos/plasma-impresario/issues/518) | [refactor] Cross-cutting complexity and consistency hardening (Window, Compose, IMAP lifecycle/parser) | ![Development][development] | [Phases at a glance](refactor-plan.md#phases-at-a-glance)                     |
| 1        | [#519](https://github.com/mikepadiernos/plasma-impresario/issues/519) | [refactor] Phase 1: Decompose MainWindow orchestration into focused controllers                        | ![Merged][merged]           | [Phase 1](refactor-plan.md#phase-1-mainwindow-decomposition)                  |
| 2        | [#520](https://github.com/mikepadiernos/plasma-impresario/issues/520) | [refactor] Phase 2: Decompose ComposeWidget into recipient, attachment, and submission coordinators    | ![Merged][merged]           | [Phase 2](refactor-plan.md#phase-2-composewidget-decomposition)               |
| 3        | [#521](https://github.com/mikepadiernos/plasma-impresario/issues/521) | [refactor] Phase 3: Harden IMAP mailbox-open lifecycle and termination paths                           | ![Merged][merged]           | [Phase 3](refactor-plan.md#phase-3-imap-task-lifecycle-hardening)             |
| 4        | [#522](https://github.com/mikepadiernos/plasma-impresario/issues/522) | [refactor] Phase 4: Harden IMAP parser response-code handling and failure paths                        | ![Merged][merged]           | [Phase 4](refactor-plan.md#phase-4-parser-response-code-hardening)            |
| 5        | [#523](https://github.com/mikepadiernos/plasma-impresario/issues/523) | [refactor] Phase 5: Enforce consistency modernization in touched code                                  | ![Merged][merged]           | [Phase 5](refactor-plan.md#phase-5-consistency-modernization-in-touched-code) |
| 6        | [#524](https://github.com/mikepadiernos/plasma-impresario/issues/524) | [quality] Phase 6: M14-aligned edge-case verification uplift for desktop and integration paths         | ![Development][development] | [Phase 6](refactor-plan.md#phase-6-edge-case-and-real-session-closure-m14)    |

Phase 0, baseline and guardrails, has no issue of its own; it is tracked on
[#518](https://github.com/mikepadiernos/plasma-impresario/issues/518). Phase 1
merged in
[PR #527](https://github.com/mikepadiernos/plasma-impresario/pull/527) and
[PR #545](https://github.com/mikepadiernos/plasma-impresario/pull/545),
Phase 2 in
[PR #538](https://github.com/mikepadiernos/plasma-impresario/pull/538),
Phase 3 in
[PR #547](https://github.com/mikepadiernos/plasma-impresario/pull/547),
Phase 4 in
[PR #549](https://github.com/mikepadiernos/plasma-impresario/pull/549) and
Phase 5 in
[PR #550](https://github.com/mikepadiernos/plasma-impresario/pull/550), all by
2026-11-29; #519 to #523 are Merged and closed.

## Sequencing

1. Tracking issue: **Defined**, then **Development** with the first phase.
2. Phases 1 and 2: **Development** when work starts, in parallel if capacity
   allows.
3. Phase 3: after or overlapping with Phase 1, since they share lifecycle
   boundaries.
4. Phase 4: after Phase 3 stabilizes parser and task assumptions.
5. Phase 5: continuous through all phases.
6. Phase 6: starts once behavior-affecting refactors settle.

While an issue is in Development, comment on it after each completed unit of
progress with what changed, the verification run, remaining work, and
relevant commit or pull request links.

[defined]: https://img.shields.io/badge/Defined-57606a
[development]: https://img.shields.io/badge/Development-9a6700
[merged]: https://img.shields.io/badge/Merged-8250df
