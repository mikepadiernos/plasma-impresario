# Refactor plan: consistency, complexity and edge-case hardening

**[Documentation](../README.md)** · **[Roadmap](../ROADMAP.md)** ·
**[Pending tasks](../TODO.md)** · **[Caveats](../CAVEATS.md)** ·
**[Edge cases](../EDGE.md)** ·
**[Milestone review (M01–M12)](m01-m12-review.md)** ·
**[Refactor issues](refactor-issue-drafts.md)**

This page explains the phased refactor that came out of the
[M01–M12 review](m01-m12-review.md): its goals, phases and exit criteria. The
GitHub issues are the source of truth for status, and
[TODO](../TODO.md#refactor-work) for blockers.

Plan recorded on 2026-11-28; issue links, statuses and progress verified as of
2026-11-29.

**Legend:** ![Merged][merged] ![Development][development] ![Defined][defined]
board status of each refactor issue · ![Done][done] phase merged ·
![In progress][in-progress] work merged, phase not finished ·
![Planned][planned] not started

> [!NOTE]
> Phases 1 to 5 are complete. Phase 1 merged in
> [PR #545](https://github.com/mikepadiernos/plasma-impresario/pull/545),
> Phase 2 in
> [PR #538](https://github.com/mikepadiernos/plasma-impresario/pull/538),
> Phase 3 in
> [PR #547](https://github.com/mikepadiernos/plasma-impresario/pull/547),
> Phase 4 in
> [PR #549](https://github.com/mikepadiernos/plasma-impresario/pull/549) and
> Phase 5 in
> [PR #550](https://github.com/mikepadiernos/plasma-impresario/pull/550),
> all on 2026-11-29, and
> [#519](https://github.com/mikepadiernos/plasma-impresario/issues/519) to
> [#523](https://github.com/mikepadiernos/plasma-impresario/issues/523) are
> Merged. The tracking issue stays in Development until Phase 6, which needs
> a real Plasma session, finishes.

## Contents

- [Goal](#goal)
- [Scope](#scope)
- [Non-goals](#non-goals)
- [Delivery approach](#delivery-approach)
- [Phases at a glance](#phases-at-a-glance)
- [Phase 0: Baseline and guardrails](#phase-0-baseline-and-guardrails)
- [Phase 1: MainWindow decomposition](#phase-1-mainwindow-decomposition)
- [Phase 2: ComposeWidget decomposition](#phase-2-composewidget-decomposition)
- [Phase 3: IMAP task lifecycle
  hardening](#phase-3-imap-task-lifecycle-hardening)
- [Phase 4: Parser response-code
  hardening](#phase-4-parser-response-code-hardening)
- [Phase 5: Consistency modernization in touched
  code](#phase-5-consistency-modernization-in-touched-code)
- [Phase 6: Edge-case and real-session closure
  (M14)](#phase-6-edge-case-and-real-session-closure-m14)
- [Progress](#progress)
- [Execution model](#execution-model)
- [Success metrics](#success-metrics)

## Goal

Reduce maintenance risk and implementation complexity in active hotspots while
improving consistency and edge-case confidence, without changing roadmap
completion semantics.

## Scope

Prioritized targets from current code and documentation state:

1. `src/Gui/Window.cpp` and `src/Gui/ComposeWidget.cpp` decomposition.
2. IMAP lifecycle and task hotspots, especially `KeepMailboxOpenTask` and
   related model coordination.
3. Parser response-code hardening for unimplemented or assert-only paths.
4. Consistency modernization in touched code (`Q_FOREACH`, string-based
   `SIGNAL`/`SLOT`, bounded debt markers).
5. Edge-case coverage uplift tied to caveat-heavy areas.
6. Real-session validation closure path aligned with
   [M14](../ROADMAP.md#m14-real-plasma-session-verification).

## Non-goals

- Do not mark roadmap features complete through refactor-only work.
- Do not rewrite working subsystems wholesale.
- Do not backport broad stylistic churn that obscures behavior changes.

## Delivery approach

Execute in small, reviewable increments. Each phase should ship independent
behavior-preserving refactors before behavior changes.

## Phases at a glance

Tracking issue:
[#518](https://github.com/mikepadiernos/plasma-impresario/issues/518)
![Development][development]. The [refactor issue index](refactor-issue-drafts.md)
lists the issue titles.

| Phase                                                                                    | Issue                                                                                   | Estimate    | Board                       | Work                                                                                                                                                                                 |
| ---------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------- | ----------- | --------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| [0: Baseline and guardrails](#phase-0-baseline-and-guardrails)                           | None (tracked on [#518](https://github.com/mikepadiernos/plasma-impresario/issues/518)) | 1 sprint    | —                           | ![In progress][in-progress] Guardrails merged; baseline not yet posted                                                                                                               |
| [1: MainWindow decomposition](#phase-1-mainwindow-decomposition)                         | [#519](https://github.com/mikepadiernos/plasma-impresario/issues/519)                   | 2–3 sprints | ![Merged][merged]           | ![Done][done] Four units merged in [PR #527](https://github.com/mikepadiernos/plasma-impresario/pull/527) and [PR #545](https://github.com/mikepadiernos/plasma-impresario/pull/545) |
| [2: ComposeWidget decomposition](#phase-2-composewidget-decomposition)                   | [#520](https://github.com/mikepadiernos/plasma-impresario/issues/520)                   | 2 sprints   | ![Merged][merged]           | ![Done][done] All three slices merged in [PR #538](https://github.com/mikepadiernos/plasma-impresario/pull/538)                                                                      |
| [3: IMAP task lifecycle hardening](#phase-3-imap-task-lifecycle-hardening)               | [#521](https://github.com/mikepadiernos/plasma-impresario/issues/521)                   | 2 sprints   | ![Merged][merged]           | ![Done][done] Lifecycle fixes and 11 tests merged in [PR #547](https://github.com/mikepadiernos/plasma-impresario/pull/547)                                                          |
| [4: Parser response-code hardening](#phase-4-parser-response-code-hardening)             | [#522](https://github.com/mikepadiernos/plasma-impresario/issues/522)                   | 1–2 sprints | ![Merged][merged]           | ![Done][done] Response-code parsing and 30 parser tests merged in [PR #549](https://github.com/mikepadiernos/plasma-impresario/pull/549)                                             |
| [5: Consistency modernization](#phase-5-consistency-modernization-in-touched-code)       | [#523](https://github.com/mikepadiernos/plasma-impresario/issues/523)                   | Continuous  | ![Merged][merged]           | ![Done][done] Typed connects, range-based loops and the `test_LegacyPatterns` ratchet merged in [PR #550](https://github.com/mikepadiernos/plasma-impresario/pull/550)               |
| [6: Edge-case and real-session closure](#phase-6-edge-case-and-real-session-closure-m14) | [#524](https://github.com/mikepadiernos/plasma-impresario/issues/524)                   | —           | ![Development][development] | ![In progress][in-progress] Offscreen cases covered; real-session checks wait for [M14](../TODO.md#refactor-phase-6-real-session-remainder)                                          |

```mermaid
flowchart TD
    P0[Phase 0: baseline and guardrails] --> P1[Phase 1: MainWindow #519]
    P0 --> P2[Phase 2: ComposeWidget #520]
    P1 --> P3[Phase 3: IMAP lifecycle #521]
    P3 --> P4[Phase 4: parser #522]
    P1 --> P6[Phase 6: edge cases and M14 #524]
    P2 --> P6
    P4 --> P6
    P5[Phase 5: consistency #523, continuous] -.-> P1
    P5 -.-> P2
    P5 -.-> P3
    P5 -.-> P4
```

## Phase 0: Baseline and guardrails

**Issue:** none; tracked on
[#518](https://github.com/mikepadiernos/plasma-impresario/issues/518).
**Estimate:** 1 sprint.

### Outcomes

- Establish a measurable baseline before structural changes.
- Ensure consistency rules are enforced for all new and touched code.

### Tasks

- Record baseline metrics in the pull request description and issue
  comments:
  - line counts for major hotspots,
  - `TODO`/`FIXME` counts by subtree,
  - edge-case coverage mix (Verified, Offscreen, Not validated).
- Add or update contributor guidance references to this plan and the
  `CLAUDE.md` guardrails.
- Ensure local diagnostics and quality checks focus on the active checkout,
  not `.worktrees/` unless explicitly targeted.

### Exit criteria

- Baseline captured and linked from the tracking issue.
- Guardrails are documented and referenced by in-flight implementation
  issues.

## Phase 1: MainWindow decomposition

**Issue:** [#519](https://github.com/mikepadiernos/plasma-impresario/issues/519)
![Merged][merged]. **Estimate:** 2–3 sprints. **Pull requests:**
[PR #527](https://github.com/mikepadiernos/plasma-impresario/pull/527) and
[PR #545](https://github.com/mikepadiernos/plasma-impresario/pull/545), merged on
2026-11-28 and 2026-11-29.

### Outcomes

- Reduce orchestration density in `src/Gui/Window.cpp`.
- Create stable boundaries for search, account and session, and desktop
  behavior.

### Suggested extraction slices

1. **Search workflow controller**
   - Owns the cross-folder and cross-account search flow and retry and
     progress coordination.
   - Candidate methods: search start, stop, retry, progress and result
     routing.
   - Delivered as `SearchAcrossController`; see [progress](#phase-1).
2. **Account and session controller**
   - Owns active account switching, per-account restore and related state
     sync.
   - Delivered as `AccountStatusMonitor`, which owns each account's
     connection and sign-in status. Active account switching and
     per-account restore stay in `MainWindow`.
3. **Desktop integration controller**
   - Owns activation token consumption, tray and task manager updates,
     desktop notifications, and startup and background transitions.
   - Delivered as `DesktopIntegration`: the tray, the unread badge, the
     activation token and running in the background. Desktop notifications
     keep their existing path.
4. **Panel and layout state coordinator**
   - Owns shell split and layout persistence and panel placement restoration.
   - Delivered as `ShellLayoutCoordinator`; `MainWindow` still builds and
     places the widgets.

### Rules

- Prefer class extraction with injected dependencies; avoid global-state
  creep.
- Keep behavior unchanged for first extraction pull requests.
- Add focused tests for each extracted controller boundary.

### Exit criteria

- `Window.cpp` responsibilities are split into at least three cohesive units.
- No regressions in affected GUI, offscreen and live tests.

## Phase 2: ComposeWidget decomposition

**Issue:** [#520](https://github.com/mikepadiernos/plasma-impresario/issues/520)
![Merged][merged]. **Estimate:** 2 sprints. **Pull request:** [PR #538](https://github.com/mikepadiernos/plasma-impresario/pull/538),
merged on 2026-11-29 (merge commit d051e47c).

### Outcomes

- Separate compose orchestration from attachment, password and submission
  concerns.

### Suggested extraction slices

The slices were delivered in reverse order (3, 2, 1); see the
[Phase 2 progress log](#phase-2).

1. **Recipient and identity mediator**
   - Reply mode transitions and identity and account consistency checks.
2. **Attachment source coordinator**
   - Local files, handoff files, remote fetches, and Nextcloud attach and
     link flows.
3. **Submission bridge**
   - Password and certificate request orchestration and submission lifecycle
     wiring.

### Rules

- Extract to behavior-preserving helpers first.
- Keep account affinity semantics intact for replies, forwards and reopened
  drafts.

### Exit criteria

- `ComposeWidget.cpp` reduced, with clear ownership boundaries.
- Existing compose, outbox and live compose checks remain green.

## Phase 3: IMAP task lifecycle hardening

**Issue:** [#521](https://github.com/mikepadiernos/plasma-impresario/issues/521)
![Merged][merged]. **Estimate:** 2 sprints. **Progress:** [Phase 3 log](#phase-3).

### Outcomes

- Make mailbox-open lifecycle and termination paths explicit and safer.

### Focus files

- `src/Imap/Tasks/KeepMailboxOpenTask.cpp`
- `src/Imap/Tasks/ObtainSynchronizedMailboxTask.cpp`
- `src/Imap/Model/Model.cpp`

### Tasks

- Replace ambiguous abort and die `TODO` paths with explicit state
  transitions.
- Add assertions with actionable error handling where state assumptions fail.
- Document transition invariants near state-handling code.
- Add or expand tests for cancellation, overlap and reconnect race paths.

### Exit criteria

- Key lifecycle `TODO`/`FIXME` markers in these files are reduced or
  converted to bounded, issue-linked markers.
- New tests cover previously implicit shutdown and replacement paths.

## Phase 4: Parser response-code hardening

**Issue:** [#522](https://github.com/mikepadiernos/plasma-impresario/issues/522)
![Merged][merged]. **Estimate:** 1–2 sprints. **Progress:** [Phase 4 log](#phase-4).

### Outcomes

- Remove assert-only branches for known response codes and fail safely.

### Focus files

- `src/Imap/Parser/Response.cpp`
- Related parser and task consumers

### Tasks

- For currently unimplemented response-code cases, either:
  - implement structured handling, or
  - convert to explicit, recoverable parse warnings or errors with bounded
    impact.
- Add parser regression tests for newly supported or handled paths.

### Exit criteria

- Assert-only response-code branches are minimized in active paths.
- Parser behavior on unsupported inputs is explicit and test-covered.

## Phase 5: Consistency modernization in touched code

**Issue:** [#523](https://github.com/mikepadiernos/plasma-impresario/issues/523)
![Merged][merged]. **Estimate:** continuous. **Progress:** [Phase 5 log](#phase-5).

### Outcomes

- Stop style drift while minimizing churn.

### Tasks

- No new `Q_FOREACH` or `foreach` usage.
- No new string-based `SIGNAL`/`SLOT` connects.
- In touched areas, opportunistically migrate to range-based loops and typed
  connects.
- Every new `TODO` or `FIXME` needs an issue link and a removal condition.

### Exit criteria

- New code follows the modernized project conventions.
- Refactor pull requests do not increase legacy-pattern usage in touched
  files.

## Phase 6: Edge-case and real-session closure (M14)

**Issue:** [#524](https://github.com/mikepadiernos/plasma-impresario/issues/524)
![Development][development]. **Progress:** [Phase 6 log](#phase-6). Aligned
with
[M14 real Plasma session verification](../ROADMAP.md#m14-real-plasma-session-verification).

### Outcomes

- Improve confidence where caveats and edge cases are still mostly offscreen
  or not validated.

### Priority scenario groups

1. Desktop integration in a real Plasma session: notifications, activation,
   tray and task manager, and portal chooser behavior.
2. Attachment and file workflows: handoff and remote fetch combinations in a
   real session and file-manager context.
3. Accessibility runtime checks: Orca, high contrast and fractional scaling,
   beyond the offscreen accessibility API checks.

### Tasks

- For each caveat-heavy area touched, add or update a matching
  [edge-case](../EDGE.md) scenario and a test or manual verification record.
- Record what is still pending for M14 in
  [TODO](../TODO.md#m14-real-plasma-session-verification) rather than
  implying completion.

### Exit criteria

- A larger `Verified` share in [edge cases](../EDGE.md) for the targeted
  scenario sets.
- M14 blockers narrowed to explicitly documented external dependencies.

## Progress

Progress is recorded per phase; the issues get matching progress comments
once they move to Development.

### Phase 0

- 2026-11-28: the consistency and refactoring guardrails were added to
  `CLAUDE.md` in 3126e568, merged with
  [PR #527](https://github.com/mikepadiernos/plasma-impresario/pull/527).
- As of 2026-11-29 the baseline metrics are not posted on the tracking issue
  [#518](https://github.com/mikepadiernos/plasma-impresario/issues/518).

### Phase 1

All of the entries below landed in 8843e269 ("gui: extract search-across
controller and split window status helpers"), merged on 2026-11-28 with
[PR #527](https://github.com/mikepadiernos/plasma-impresario/pull/527) (merge
commit 4569a073). They were not built on the maintainer's macOS host at the
time. On 2026-11-29 the Phase 2 branch, which contains them, built and passed
in the dev container; see the
[resolved build blocker](../TODO.md#refactor-local-build-validation-blocker).

- 2026-11-28: started Phase 1 with a behavior-preserving extraction in
  `src/Gui/Window.cpp`: search, Unified Inbox and mailbox status assembly was
  split from `updateMessageListStatus()` into:
  - `collectSearchStatus(...)`
  - `collectUnifiedInboxStatus(...)`
  - `collectMailboxStatus(...)`
- 2026-11-28: continued the search-workflow decomposition:
  - `MainWindow` search-across methods now delegate to
    `SearchAcrossController` (start, stop, retry, progress, leave and related
    account-search helpers), keeping the `MainWindow` API shape unchanged.
  - Added `src/Gui/SearchAcrossController.cpp` to the `DesktopGui` CMake
    source list so the extracted implementation is built.
- 2026-11-28: continued the action-state decomposition in
  `src/Gui/Window.cpp`, with behavior preserved:
  - `updateSelectionActions()` now delegates thread-eligibility evaluation to
    `canSelectCurrentThread()`.
  - `updateRelatedActions()` now orchestrates focused helpers:
    `hasKnownField(...)`, `applyRelatedActionState(...)`,
    `disableRelatedActions()` and `updateBulkSelectionActions()`.
- 2026-11-28: continued the list-status decomposition in
  `src/Gui/Window.cpp`, with behavior preserved:
  - `updateMessageListStatus()` now delegates the selected-count append,
    clear-search action gating and final status commit to
    `appendSelectionStatus(...)`,
    `updateClearSearchAndFiltersActionState()` and
    `applyMessageListStatus(...)`.
- 2026-11-28: continued the search-status decomposition in
  `src/Gui/Window.cpp`, with behavior preserved:
  - `collectSearchStatus(...)` now delegates server-continuation eligibility,
    search-status action visibility, search-coverage aggregation and Search
    Results panel sync to `canContinueSearchOnServer()`,
    `updateSearchStatusActionVisibility(...)`,
    `accumulateSearchCoverage(...)`, `appendSearchCoverageStatus(...)` and
    `syncSearchResultsPanelStatus(...)`.
- 2026-11-28: continued the Unified Inbox status decomposition in
  `src/Gui/Window.cpp`, with behavior preserved:
  - `collectUnifiedInboxStatus(...)` now delegates account availability
    grouping and status text to `collectUnifiedAccountAvailability(...)` and
    `appendUnifiedAvailabilityStatus(...)`.
- 2026-11-28: continued the mailbox-status decomposition in
  `src/Gui/Window.cpp`, with behavior preserved:
  - `collectMailboxStatus(...)` now delegates search-failure, count and
    filter-status assembly to `collectMailboxSearchFailureStatus(...)`,
    `appendMailboxCountStatus(...)` and `appendMailboxFilterStatus(...)`.
- 2026-11-29: f4202f23 added a missing include to `SearchAcrossController`
  for complete type usage.

The remaining slices merged on 2026-11-29 with
[PR #545](https://github.com/mikepadiernos/plasma-impresario/pull/545). Each is
behavior-preserving, adds a QtTest suite and has a progress comment on
[#519](https://github.com/mikepadiernos/plasma-impresario/issues/519).

- 2026-11-29, 5981fb31: **desktop integration controller.**
  `DesktopIntegration` owns the tray icon and its menu, the tray's
  appearance, the unread badge and launcher entry, the activation token and
  running in the background; `MainWindow` keeps thin forwards. Recreating the
  tray no longer adds a duplicate unread-count connection.
  `test_DesktopIntegration` has 13 cases.
- 2026-11-29, 042ccf95: **shell layout coordinator.**
  `ShellLayoutCoordinator` owns the left, right and footer region state,
  pending splitter sizes, panel fitting and the saved extents.
  `test_ShellLayoutCoordinator` has 11 cases.
- 2026-11-29, fd38ba3b: **account status monitor.** `AccountStatusMonitor`
  owns each IMAP account's connection states and reconnect times, and turns
  the model's connection, offline, network and sign-in signals into account
  statuses. `test_AccountStatusMonitor` has 14 cases.
- **Verification, 2026-11-29:** in the dev container, the build is clean,
  the offscreen suite runs 249 tests with only the three known failures
  [#539](https://github.com/mikepadiernos/plasma-impresario/issues/539) to
  [#541](https://github.com/mikepadiernos/plasma-impresario/issues/541), and
  `live-imap-accounts.sh`, `live-imap-panels.sh` and `live-imap-compose.sh`
  pass.

> [!NOTE]
> Line counts on 2026-11-29: `src/Gui/Window.cpp` had 12,359 lines before
> 8843e269, 14,344 after it and 14,434 before PR #545, and has 13,985 now;
> `Window.h` went from 1,816 to 1,773 lines. The extracted units are
> `SearchAcrossController.cpp` (591), `DesktopIntegration.cpp` (246),
> `ShellLayoutCoordinator.cpp` (353) and `AccountStatusMonitor.cpp` (140).
> `Window.cpp` is still larger than the count recorded before 8843e269.

### Phase 2

All entries merged on 2026-11-29 with
[PR #538](https://github.com/mikepadiernos/plasma-impresario/pull/538) (merge commit
d051e47c). Each slice is behavior-preserving and adds a QtTest suite;
each has a progress comment on
[#520](https://github.com/mikepadiernos/plasma-impresario/issues/520).

- 2026-11-29, 558dd148: **submission bridge.** `ComposeSubmissionBridge`
  owns password and certificate request orchestration and the submission
  lifecycle wiring. `test_ComposeSubmissionBridge` has 8 cases.
- 2026-11-29, 157f23bb: **attachment source coordinator.**
  `ComposeAttachmentSources` owns local, handoff, remote and Nextcloud
  attachment flows and unfinished-transfer tracking. `ComposeWidget` keeps
  the notices and thin `slotAttachFiles` and `attachRequestedFiles`
  wrappers. `test_ComposeAttachmentSources` has 7 cases.
- 2026-11-29, 761f6b41: **recipient and identity mediator.**
  `ComposeIdentityMediator` owns account selection, identities, the
  submission factory, draft sender, sending and sender problems, and reply
  recipients, behind a `ComposeAccountDirectory` seam that
  `MainWindow` implements. The reply-mode actions stay in the widget because
  they are UI state. All `foreach` and `Q_FOREACH` loops in
  `ComposeWidget.cpp` became range-based loops; its two string-based `SLOT()`
  timer calls were left for [Phase 5](#phase-5), which converted them.
  `test_ComposeIdentityMediator` has 17 cases.
- **Verification, 2026-11-29:** in the dev container, the build is clean,
  the offscreen suite runs 246 tests with only three failures that also fail
  on `main`, `live-imap-compose.sh` passes 9 of 9 and
  `live-imap-accounts.sh` passes. The three failures and an intermittent
  live check are bugs
  [#539](https://github.com/mikepadiernos/plasma-impresario/issues/539) to
  [#542](https://github.com/mikepadiernos/plasma-impresario/issues/542) in
  [bugs](../BUGS.md), and #542 is fixed; container pitfalls are in
  [TODO](../TODO.md#refactor-test-failures-and-pitfalls).

> [!NOTE]
> Line counts on 2026-11-29: `src/Gui/ComposeWidget.cpp` went from 2,680 to
> 2,251 lines and `ComposeWidget.h` has 296. The new units are
> `ComposeSubmissionBridge.cpp` (195), `ComposeAttachmentSources.cpp` (298)
> and `ComposeIdentityMediator.cpp` (270).

### Phase 3

All entries merged on 2026-11-29 with
[PR #547](https://github.com/mikepadiernos/plasma-impresario/pull/547). Each
fix has a test in `test_Imap_Tasks_KeepMailboxOpen`, and each change has a
progress comment on
[#521](https://github.com/mikepadiernos/plasma-impresario/issues/521).

- 2026-11-29, a01220b9: **explicit stop paths in `KeepMailboxOpenTask`.**
  `stopOwnActivity()` stops the NOOP, IDLE and fetch timers, and
  `dropRequestedFetches()` marks queued envelopes and parts unavailable
  instead of leaving them loading. `abort()` and `die()` call both, `die()`
  runs once, and a dead or aborted task starts no NOOP, fetch, resync or
  switch. Fixes four races: a NOOP sent after the connection was killed, the
  envelope timer opening a new connection after the task detached, a switch
  to another mailbox stranded when the connection died during the handover,
  and a switch stranded behind a refused `SELECT`.
- 2026-11-29, 4fe284b2: **leaving the mailbox after a failed sync.** When
  UID SEARCH, FETCH FLAGS or new-arrival UID discovery fails,
  `ObtainSynchronizedMailboxTask` now leaves the mailbox through
  `UnSelectTask` before it reports the failure. Before, the mailbox stayed
  selected with no task maintaining it, and the server's next `EXISTS`
  broke the connection with an "unexpected response" error.
- 2026-11-29, 816c2076: **unanswered `LOGOUT`.** `Parser::logout()` scheduled
  its socket close after the `return` statement, so it never ran; the socket
  now closes after a second unless the server answers first. `killParser()`
  tells dying tasks whether the connection closed normally or after an
  error.
- 2026-11-29, 2f4f549d and a5c4ed19: **tests.**
  `test_Imap_Tasks_KeepMailboxOpen` has 11 cases; 8 fail without the fixes
  and 3 guard existing behavior (going offline, a clean disconnect and a
  mailbox removed while its sync waits).
- **Verification, 2026-11-29:** in the dev container, the build is clean,
  the offscreen suite runs 250 tests with only the three known failures
  [#539](https://github.com/mikepadiernos/plasma-impresario/issues/539) to
  [#541](https://github.com/mikepadiernos/plasma-impresario/issues/541), and
  `live-imap-accounts.sh`, `live-imap-panels.sh` and `live-imap-compose.sh`
  pass.

> [!NOTE]
> `FIXME` and `TODO` markers on 2026-11-29: `KeepMailboxOpenTask.cpp` went
> from 16 to 0, `ObtainSynchronizedMailboxTask.cpp` from 7 to 1 and
> `Model.cpp` from 6 to 0. The remaining marker is a debug-only assertion
> tracked as
> [#546](https://github.com/mikepadiernos/plasma-impresario/issues/546).

### Phase 4

All entries merged on 2026-11-29 with
[PR #549](https://github.com/mikepadiernos/plasma-impresario/pull/549).
Each change has a test in `test_Imap_Parser_parse` and a progress comment on
[#522](https://github.com/mikepadiernos/plasma-impresario/issues/522).

- 2026-11-29, 1915ab67: **structured response codes.** `MODIFIED`
  (RFC 7162), `URLMECH` (RFC 4467), `ANNOTATIONS` (RFC 5257) and `METADATA`
  (RFC 5464) were commented out of the recognizer, so they arrived as plain
  `ATOM` text and their `Q_ASSERT(false)` branches were dead. They are now
  recognized and validated against their grammars, and malformed input throws
  `InvalidResponseCode`. No consumer read these codes, so nothing else
  changes.
- 2026-11-29, 1915ab67: **response codes that are not token lists.** RFC 3501
  allows `atom [SP text]` inside the brackets. A `REFERRAL` URL containing
  `*` made the whole response fail to parse; such codes now keep their text.
- 2026-11-29, 1915ab67: **error offsets.** `INTERNALDATE` errors report the
  offset of the date value instead of the position after it, and the other
  parser markers are replaced by explanations.
- 2026-11-29, ef982662: **tests.** 30 new cases cover valid and malformed
  codes, whitespace in quoted `NOUPDATE` and `NEWNAME` values, the `REFERRAL`
  URL and the `INTERNALDATE` offset. The new code rows, the `REFERRAL` case
  and the offset case fail without the fix.
- **Follow-up:** `LowLevelParser::getSequence()` expands every range in a
  server-sent sequence set, so one oversized range can exhaust memory. This
  predates the refactor and is tracked in
  [#548](https://github.com/mikepadiernos/plasma-impresario/issues/548).
- **Verification, 2026-11-29:** in the dev container, the build is clean,
  the offscreen suite runs 250 tests with only the three known failures
  [#539](https://github.com/mikepadiernos/plasma-impresario/issues/539) to
  [#541](https://github.com/mikepadiernos/plasma-impresario/issues/541), and
  `live-imap-accounts.sh`, `live-imap-panels.sh` and `live-imap-compose.sh`
  pass.

> [!NOTE]
> Markers in `src/Imap/Parser/Response.cpp` on 2026-11-29: `FIXME` and
> `TODO` went from 13 to 0 and `Q_ASSERT(false)` from 4 to 1. The remaining
> assertion guards an unreachable enum value in a debug dump.

### Phase 5

All entries merged on 2026-11-29 with
[PR #550](https://github.com/mikepadiernos/plasma-impresario/pull/550), with a progress
comment on [#523](https://github.com/mikepadiernos/plasma-impresario/issues/523).

- 2026-11-29, 1a3cf5e2: **typed shortcut actions.**
  `ShortcutHandler::createAction()` takes a receiver and a member pointer or
  functor instead of a `SLOT()` string, so a missing slot fails to compile.
  All 36 `Window` call sites, the `QTimer::singleShot()` calls in `Window` and
  `ComposeWidget`, and the 10 `Q_FOREACH` loops in `Window` use typed forms.
- 2026-11-29, f95a1bfe: **IMAP files.** `Model`, `Parser`, `Response` and
  `ImapTask` use member-pointer timers and range-based loops, 30 loops in
  all. Loops whose bodies can run task callbacks that change the container,
  such as task completion, failure and abort or password and SSL-policy
  notifications, iterate an explicit copy, as `Q_FOREACH` did.
- 2026-11-29, 30d7d6e5: **ratchet.** `tools/check-legacy-patterns.py` runs as
  `test_LegacyPatterns`. It counts `Q_FOREACH` and `foreach` loops,
  `SIGNAL()` and `SLOT()` connects, and `TODO` and `FIXME` markers without an
  issue reference in each file under `src/` and `tests/`, outside `3rdparty`.
  It fails when a count rises or a new file has one; `--update` tightens the
  committed baseline after a cleanup.
- 2026-11-29, e153fa04: **process.** `CONTRIBUTING.md` documents the rule, and
  a new pull request template carries the checklist.
- **Verification, 2026-11-29:** in the dev container, the build is clean,
  the offscreen suite runs 251 tests with only the three known failures
  [#539](https://github.com/mikepadiernos/plasma-impresario/issues/539) to
  [#541](https://github.com/mikepadiernos/plasma-impresario/issues/541), and
  `live-imap-accounts.sh`, `live-imap-panels.sh` and `live-imap-compose.sh`
  pass. The ratchet fails on a scratch copy with an injected `Q_FOREACH`, a
  new file with string connects and an untracked `TODO`.

> [!NOTE]
> Repository totals on 2026-11-29: loops went from 151 to 111 and string
> connects from 232 to 176. Untracked `TODO` and `FIXME` markers stay at 107;
> the ratchet keeps them from growing. The remaining string arguments to
> `QDesktopServices::setUrlHandler()` are method names that API requires.

### Phase 6

- 2026-11-29, 28e6251e: **<kbd>F6</kbd> and collapsed panes.** A splitter
  column dragged shut keeps its panes visible at zero size, so <kbd>F6</kbd>
  stopped on the hidden folder tree. `cycleFocusRegion()` now also skips
  targets without a visible region; `focusSkipsHiddenAndCollapsedPanes` covers
  the collapsed column, reopening it and the one-at-a-time layout.
- 2026-11-29, 197c821c: **background start.** The `--background` decision
  moved from `main.cpp` to `BackgroundRunning::startsHidden()`, so a leftover
  autostart entry is unit-tested, as is an autostart folder that cannot be
  created.
- **Verification, 2026-11-29:** in the dev container, the offscreen suite runs
  252 tests with only the known failures
  [#539](https://github.com/mikepadiernos/plasma-impresario/issues/539) to
  [#541](https://github.com/mikepadiernos/plasma-impresario/issues/541), the
  three live scripts pass and the legacy-pattern ratchet reports nothing new.
- **Remaining:** the three scenario groups need a real Plasma session; see
  [TODO](../TODO.md#refactor-phase-6-real-session-remainder).

## Execution model

### Branching

- Keep work scoped per issue or feature branch.
- Prefer one extraction slice per pull request to simplify review and
  rollback.

### Verification cadence

Minimum per pull request:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

On a host without the Qt 6 and KDE Frameworks 6 toolchain, run the same steps
in the dev container, as in
[building outside Plasma](../../CONTRIBUTING.md#building-outside-plasma). Known
container pitfalls are in
[TODO](../TODO.md#refactor-test-failures-and-pitfalls).

When relevant to changed areas, also run the targeted live scripts from
[how to run](../quality/e2e-coverage.md#how-to-run).

### Documentation updates per phase

- Update caveat and edge-case references only when behavior or verification
  status changes.
- Keep blockers and resumable handoffs in [TODO](../TODO.md) only.

### Issues

The tracking issue and one issue per phase exist on GitHub; see the
[refactor issue index](refactor-issue-drafts.md). Each phase issue lists its
scope, deliverables, validation commands and acceptance criteria.

## Success metrics

Track across the plan:

- reduced line count and function density in `Window.cpp` and
  `ComposeWidget.cpp`,
- reduced `TODO`/`FIXME` concentration in IMAP lifecycle and parser hotspots,
- more `Verified` scenarios in [edge cases](../EDGE.md),
- no new legacy loop or connect patterns in touched code,
- no regression in the test suites used by affected paths.

[defined]: https://img.shields.io/badge/Defined-57606a
[development]: https://img.shields.io/badge/Development-9a6700
[in-progress]: https://img.shields.io/badge/In_progress-9a6700
[planned]: https://img.shields.io/badge/Planned-6e7781
[done]: https://img.shields.io/badge/Done-1a7f37
[merged]: https://img.shields.io/badge/Merged-8250df
