# Refactor plan: consistency, complexity, and edge-case hardening

**[Documentation](../README.md)** · **[Roadmap](../ROADMAP.md)** ·
**[Pending tasks](../TODO.md)** · **[Caveats](../CAVEATS.md)** ·
**[Edge cases](../EDGE.md)** · **[Milestone review (M01–M12)](m01-m12-review.md)** ·
**[Issue drafts](refactor-issue-drafts.md)**

Plan snapshot recorded on 2026-11-28.

## Goal

Reduce maintenance risk and implementation complexity in active hotspots while
improving consistency and edge-case confidence, without changing roadmap
completion semantics.

## Scope

Prioritized targets from current code and documentation state:

1. `src/Gui/Window.cpp` and `src/Gui/ComposeWidget.cpp` decomposition.
2. IMAP lifecycle/task hotspots (especially `KeepMailboxOpenTask` and related
   model coordination).
3. Parser response-code hardening for unimplemented or assert-only paths.
4. Consistency modernization in touched code (`Q_FOREACH`, string-based
   `SIGNAL`/`SLOT`, bounded debt markers).
5. Edge-case coverage uplift tied to caveat-heavy areas.
6. Real-session validation closure path aligned with M15.

## Non-goals

- Do not mark roadmap features complete via refactor-only work.
- Do not rewrite working subsystems wholesale.
- Do not backport broad stylistic churn that obscures behavior changes.

## Delivery approach

Execute in small, reviewable increments. Each phase should ship independent
behavior-preserving refactors before behavior changes.

---

## Phase 0 — Baseline and guardrails (1 sprint)

### Outcomes

- Establish measurable baseline before structural changes.
- Ensure consistency rules are enforced for all new/touched code.

### Tasks

- Record baseline metrics in PR description and issue comments:
  - line counts for major hotspots,
  - TODO/FIXME counts by subtree,
  - edge-case coverage mix (Verified/Offscreen/Not validated).
- Add/update contributor guidance references to this plan and the
  `CLAUDE.md` guardrails.
- Ensure local diagnostics and quality checks focus on active checkout (not
  `.worktrees/` unless explicitly targeted).

### Exit criteria

- Baseline captured and linked from tracking issue.
- Guardrails are documented and referenced by in-flight implementation issues.

---

## Phase 1 — `MainWindow` decomposition (2–3 sprints)

### Outcomes

- Reduce orchestration density in `src/Gui/Window.cpp`.
- Create stable boundaries for search, account/session, and desktop behavior.

### Suggested extraction slices

1. **Search workflow controller**
   - Owns cross-folder/account search flow and retry/progress coordination.
   - Candidate methods: search start/stop/retry/progress/result routing.
2. **Account/session controller**
   - Owns active account switching, per-account restore, and related state sync.
3. **Desktop integration controller**
   - Owns activation token consumption, tray/task manager updates, desktop
     notifications, and startup/background transitions.
4. **Panel/layout state coordinator**
   - Owns shell split/layout persistence and panel placement restoration.

### Rules

- Prefer class extraction with injected dependencies; avoid global-state creep.
- Keep behavior unchanged for first extraction PRs.
- Add focused tests for each extracted controller boundary.

### Exit criteria

- `Window.cpp` responsibilities are split into at least three cohesive units.
- No regressions in affected GUI/offscreen/live tests.

---

## Phase 2 — `ComposeWidget` decomposition (2 sprints)

### Outcomes

- Separate compose orchestration from attachment/password/submission concerns.

### Suggested extraction slices

1. **Recipient/identity mediator**
   - Reply mode transitions, identity/account consistency checks.
2. **Attachment source coordinator**
   - Local files, handoff files, remote fetches, Nextcloud attach/link flows.
3. **Submission bridge**
   - Password/certificate request orchestration and submission lifecycle wiring.

### Rules

- Extract to behavior-preserving helpers first.
- Keep account affinity semantics intact for replies/forwards and reopened
  drafts.

### Exit criteria

- `ComposeWidget.cpp` reduced with clear ownership boundaries.
- Existing compose/outbox/live compose checks remain green.

---

## Phase 3 — IMAP task lifecycle hardening (2 sprints)

### Outcomes

- Make mailbox-open lifecycle and termination paths explicit and safer.

### Focus files

- `src/Imap/Tasks/KeepMailboxOpenTask.cpp`
- `src/Imap/Tasks/ObtainSynchronizedMailboxTask.cpp`
- `src/Imap/Model/Model.cpp`

### Tasks

- Replace ambiguous abort/die TODO paths with explicit state transitions.
- Add assertions with actionable error handling where state assumptions fail.
- Document transition invariants near state-handling code.
- Add/expand tests for cancellation, overlap, and reconnect race paths.

### Exit criteria

- Key lifecycle TODO/FIXME markers in these files are reduced or converted to
  bounded issue-linked markers.
- New tests cover previously implicit shutdown/replacement paths.

---

## Phase 4 — Parser response-code hardening (1–2 sprints)

### Outcomes

- Remove assert-only branches for known response codes and fail safely.

### Focus files

- `src/Imap/Parser/Response.cpp`
- Related parser/task consumers

### Tasks

- For currently unimplemented response-code cases, either:
  - implement structured handling, or
  - convert to explicit, recoverable parse warnings/errors with bounded impact.
- Add parser regression tests for newly supported/handled paths.

### Exit criteria

- Assert-only response-code branches are minimized in active paths.
- Parser behavior on unsupported inputs is explicit and test-covered.

---

## Phase 5 — Consistency modernization in touched code (continuous)

### Outcomes

- Stop style drift while minimizing churn.

### Tasks

- No new `Q_FOREACH` / `foreach` usage.
- No new string-based `SIGNAL`/`SLOT` connects.
- For touched areas, opportunistically migrate to range-based loops and typed
  connects.
- For any new `TODO`/`FIXME`, require issue link + removal condition.

### Exit criteria

- New code follows modernized project conventions.
- Refactor PRs do not increase legacy-pattern usage in touched files.

---

## Phase 6 — Edge-case and real-session closure path (M15-aligned)

### Outcomes

- Improve confidence where caveats and edge cases are still mostly offscreen or
  not validated.

### Priority scenario groups

1. Desktop integration in real Plasma session:
   notifications, activation, tray/task manager, portal chooser behavior.
2. Attachment/file workflows:
   handoff + remote fetch combinations in real session/file-manager context.
3. Accessibility runtime checks:
   Orca/high-contrast/fractional scaling beyond offscreen accessibility API
   checks.

### Tasks

- For each caveat-heavy area touched, add or update a matching `docs/EDGE.md`
  scenario and a test/manual verification record.
- Record what is still pending for M15 rather than implying completion.

### Exit criteria

- Increased `Verified` share in `docs/EDGE.md` for the targeted scenario sets.
- M15 blockers narrowed to explicitly documented external dependencies.

---

## Progress

- 2026-11-28: Started Phase 1 with a behavior-preserving extraction in
  `src/Gui/Window.cpp`: search/unified/mailbox status assembly was split from
  `updateMessageListStatus()` into:
  - `collectSearchStatus(...)`
  - `collectUnifiedInboxStatus(...)`
  - `collectMailboxStatus(...)`
- 2026-11-28: Continued Phase 1 search-workflow decomposition:
  - `MainWindow` search-across methods now delegate to
    `SearchAcrossController` (`start/stop/retry/progress/leave` and related
    account-search helpers), keeping `MainWindow` API shape unchanged.
  - Added `src/Gui/SearchAcrossController.cpp` to the `DesktopGui` CMake source
    list so the extracted implementation is built.
- 2026-11-28: Continued Phase 1 action-state decomposition in
  `src/Gui/Window.cpp` with behavior-preserving helper extraction:
  - `updateSelectionActions()` now delegates thread-eligibility evaluation to
    `canSelectCurrentThread()`.
  - `updateRelatedActions()` now orchestrates focused helpers:
    `hasKnownField(...)`, `applyRelatedActionState(...)`,
    `disableRelatedActions()`, and `updateBulkSelectionActions()`.
- 2026-11-28: Continued Phase 1 list-status decomposition in
  `src/Gui/Window.cpp` with behavior preserved:
  - `updateMessageListStatus()` now delegates selected-count append,
    clear-search action gating, and final status commit to
    `appendSelectionStatus(...)`,
    `updateClearSearchAndFiltersActionState()`, and
    `applyMessageListStatus(...)`.
- 2026-11-28: Continued Phase 1 search-status decomposition in
  `src/Gui/Window.cpp` with behavior preserved:
  - `collectSearchStatus(...)` now delegates server-continuation eligibility,
    search-status action visibility updates, search-coverage aggregation, and
    Search Results panel sync to `canContinueSearchOnServer()`,
    `updateSearchStatusActionVisibility(...)`,
    `accumulateSearchCoverage(...)`,
    `appendSearchCoverageStatus(...)`, and
    `syncSearchResultsPanelStatus(...)`.
- 2026-11-28: Continued Phase 1 Unified Inbox status decomposition in
  `src/Gui/Window.cpp` with behavior preserved:
  - `collectUnifiedInboxStatus(...)` now delegates account availability
    grouping and status text appending to
    `collectUnifiedAccountAvailability(...)` and
    `appendUnifiedAvailabilityStatus(...)`.
- 2026-11-28: Continued Phase 1 mailbox-status decomposition in
  `src/Gui/Window.cpp` with behavior preserved:
  - `collectMailboxStatus(...)` now delegates search-failure, count, and
    filter-status assembly to
    `collectMailboxSearchFailureStatus(...)`,
    `appendMailboxCountStatus(...)`, and
    `appendMailboxFilterStatus(...)`.

## Execution model

### Branching

- Keep work scoped per issue/feature branch.
- Prefer one extraction slice per PR to simplify review and rollback.

### Verification cadence

Minimum per PR:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

When relevant to changed areas, also run targeted live scripts from
`docs/e2e-coverage.md#how-to-run`.

### Documentation updates per phase

- Update caveat/edge references only when behavior or verification status
  changes.
- Keep blockers and resumable handoffs in `docs/TODO.md` only.

## Suggested issue breakdown

Create one parent tracking issue for this plan and child issues per phase:

- Phase 1: MainWindow decomposition
- Phase 2: ComposeWidget decomposition
- Phase 3: IMAP lifecycle hardening
- Phase 4: Parser response-code hardening
- Phase 5: Consistency modernization policy enforcement
- Phase 6: M15-aligned edge-case verification closure

Each child issue should include:

- explicit in-scope files,
- behavior invariants,
- validation commands,
- rollback strategy.

## Success metrics

Track across the plan:

- reduced LOC and function density in `Window.cpp` / `ComposeWidget.cpp`,
- reduced TODO/FIXME concentration in IMAP lifecycle/parser hotspots,
- increased `Verified` scenarios in `docs/EDGE.md`,
- no new legacy loop/connect patterns in touched code,
- no regression in test suites used by affected paths.
