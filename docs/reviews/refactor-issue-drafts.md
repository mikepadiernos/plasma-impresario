# Board-ready issue drafts for refactor plan

**[Documentation](../README.md)** · **[Refactor plan](refactor-plan.md)** ·
**[Roadmap](../ROADMAP.md)** · **[Pending tasks](../TODO.md)** ·
**[Caveats](../CAVEATS.md)** · **[Edge cases](../EDGE.md)**

Drafts recorded on 2026-11-28.

Use these as copy/paste issue bodies for a parent tracking issue and child
execution issues.

## Suggested labels

- `refactor`
- `technical-debt`
- `quality`

(Apply additional scope labels such as `gui`, `imap`, `parser`, `tests` as
needed.)

## Parent issue draft

### Title

`[refactor] Cross-cutting complexity and consistency hardening (Window, Compose, IMAP lifecycle/parser)`

### Body

```markdown
## Summary

Track phased refactor work that reduces complexity and maintenance risk in
`MainWindow`, `ComposeWidget`, and IMAP lifecycle/parser hotspots while
improving consistency and edge-case confidence.

Source plan: `docs/reviews/refactor-plan.md`
Project guardrails: `CLAUDE.md` → `Consistency and refactoring guardrails`

## Why

Current complexity and debt concentration increases review cost and regression
risk:

- Very large orchestration files (`src/Gui/Window.cpp`, `src/Gui/ComposeWidget.cpp`)
- TODO/FIXME concentration in IMAP lifecycle and parser paths
- High share of offscreen/not-validated edge scenarios in `docs/EDGE.md`

## Scope

- Structural decomposition in GUI orchestration hotspots
- IMAP task lifecycle hardening
- Parser response-code hardening
- Consistency modernization in touched code
- M15-aligned edge-case verification uplift

## Out of scope

- Marking roadmap feature checkboxes complete through refactor-only changes
- Large rewrites of already stable subsystems

## Child issues

- [ ] Phase 1: MainWindow decomposition
- [ ] Phase 2: ComposeWidget decomposition
- [ ] Phase 3: IMAP lifecycle hardening
- [ ] Phase 4: Parser response-code hardening
- [ ] Phase 5: Consistency modernization enforcement
- [ ] Phase 6: M15-aligned edge-case verification uplift

## Global acceptance criteria

- Complexity reduced in targeted hotspots with preserved behavior
- No regressions in relevant test suites
- New/touched code follows modernization guardrails
- Caveat/edge documentation updated when behavior or verification changes

## Tracking

Record progress and blocker handoffs in `docs/TODO.md` (single source of truth).
```

---

## Child issue 1 draft — Phase 1

### Title

`[refactor] Phase 1: Decompose MainWindow orchestration into focused controllers`

### Body

```markdown
## Summary

Reduce orchestration density in `src/Gui/Window.cpp` by extracting cohesive
controllers and preserving behavior.

Parent: <PARENT_ISSUE_LINK>
Plan section: `docs/reviews/refactor-plan.md` (Phase 1)

## In scope

- Extract search workflow coordination from `MainWindow`
- Extract account/session switching + restoration coordination
- Extract desktop integration coordination (activation, tray/task manager,
  notifications) where practical
- Add/adjust focused tests around extracted boundaries

## Out of scope

- UX behavior changes not required by refactor
- Cross-subsystem rewrites

## Deliverables

- New controller/helper units with clear responsibilities and injected dependencies
- `MainWindow` delegation to extracted units
- Updated tests for affected boundaries

## Validation

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

Run targeted tests for main-window shell/search/account flows as applicable.

## Acceptance criteria

- `Window.cpp` responsibility footprint reduced
- No behavior regressions in covered window workflows
- New/touched code uses typed connects and modern loops
```

---

## Child issue 2 draft — Phase 2

### Title

`[refactor] Phase 2: Decompose ComposeWidget into recipient, attachment, and submission coordinators`

### Body

```markdown
## Summary

Split `src/Gui/ComposeWidget.cpp` responsibilities into cohesive units while
preserving compose and account-affinity behavior.

Parent: <PARENT_ISSUE_LINK>
Plan section: `docs/reviews/refactor-plan.md` (Phase 2)

## In scope

- Recipient/identity mediation extraction
- Attachment source coordination extraction (local/handoff/remote/Nextcloud)
- Submission bridge extraction (password/certificate/submission wiring)
- Focused tests for compose orchestration boundaries

## Out of scope

- New compose feature development
- Protocol behavior changes outside current semantics

## Deliverables

- Extracted units with stable interfaces
- Reduced `ComposeWidget` orchestration density
- Updated compose/outbox tests where needed

## Validation

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

Run compose-focused tests (including live compose scripts when relevant).

## Acceptance criteria

- Compose behavior preserved (account affinity, reply/forward handling,
  submission prompts)
- Tests covering extracted seams are green
- No new legacy Qt loop/connect patterns in touched code
```

---

## Child issue 3 draft — Phase 3

### Title

`[refactor] Phase 3: Harden IMAP mailbox-open lifecycle and termination paths`

### Body

```markdown
## Summary

Make lifecycle transitions explicit and safer in IMAP open-mailbox task handling,
with improved cancellation/reconnect behavior.

Parent: <PARENT_ISSUE_LINK>
Plan section: `docs/reviews/refactor-plan.md` (Phase 3)

## In scope

- `src/Imap/Tasks/KeepMailboxOpenTask.cpp`
- `src/Imap/Tasks/ObtainSynchronizedMailboxTask.cpp`
- `src/Imap/Model/Model.cpp` lifecycle coordination touchpoints

## Tasks

- Replace ambiguous abort/die TODO paths with explicit transitions
- Add actionable handling for invalid state assumptions
- Add/expand tests for overlap/cancellation/reconnect races

## Deliverables

- Reduced lifecycle ambiguity and bounded debt markers
- New or expanded tests for previously implicit transitions

## Validation

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

Plus targeted IMAP task/lifecycle tests.

## Acceptance criteria

- Lifecycle transitions are explicit and test-covered
- Relevant TODO/FIXME markers are reduced or issue-linked and bounded
- No regressions in synchronization/open-mailbox scenarios
```

---

## Child issue 4 draft — Phase 4

### Title

`[refactor] Phase 4: Harden IMAP parser response-code handling and failure paths`

### Body

```markdown
## Summary

Reduce assert-only and placeholder behavior in parser response-code handling by
implementing structured handling or explicit recoverable failures.

Parent: <PARENT_ISSUE_LINK>
Plan section: `docs/reviews/refactor-plan.md` (Phase 4)

## In scope

- `src/Imap/Parser/Response.cpp`
- Related parser consumers/tests as required

## Tasks

- Implement handling for currently placeholder response-code branches where practical
- Convert unsupported paths to explicit recoverable parse warnings/errors
- Add parser regression tests for handled/safe-failure cases

## Deliverables

- Safer parser behavior for unhandled/edge response codes
- Test coverage for new handling/failure semantics

## Validation

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

Plus targeted parser tests.

## Acceptance criteria

- Assert-only branches reduced in active parser paths
- Unsupported inputs fail predictably and safely
- Parser test coverage expanded for touched response-code cases
```

---

## Child issue 5 draft — Phase 5

### Title

`[refactor] Phase 5: Enforce consistency modernization in touched code`

### Body

```markdown
## Summary

Prevent style drift during refactor execution by enforcing modernization
rules in all new/touched code.

Parent: <PARENT_ISSUE_LINK>
Plan section: `docs/reviews/refactor-plan.md` (Phase 5)

## In scope

- Touched files in refactor PRs
- Consistency checks for loops/connect style and debt marker quality

## Tasks

- No new `Q_FOREACH` / `foreach`
- No new string-based `SIGNAL`/`SLOT`
- New debt markers require issue link + removal condition
- Opportunistic modernization in touched lines

## Deliverables

- Refactor PR checklist item for consistency guardrails
- Optional lightweight script/checklist references in contributing workflow

## Validation

- PR review checklist compliance
- Build/test baseline remains green

## Acceptance criteria

- No new legacy loop/connect patterns introduced in touched code
- Debt markers in touched code are bounded and traceable
```

---

## Child issue 6 draft — Phase 6

### Title

`[quality] Phase 6: M15-aligned edge-case verification uplift for desktop and integration paths`

### Body

```markdown
## Summary

Increase real-environment confidence in caveat-heavy areas by converting priority
edge scenarios from not-validated/offscreen-only toward verified evidence,
aligned with M15.

Parent: <PARENT_ISSUE_LINK>
Plan section: `docs/reviews/refactor-plan.md` (Phase 6)

## Priority scenario groups

1. Desktop integration in real Plasma session:
   notifications, activation tokens, tray/task manager, portal behavior
2. Attachment/file handoff and remote fetch workflows in real desktop context
3. Accessibility runtime checks with Orca/high-contrast/fractional scaling

## Tasks

- For each touched caveat-heavy area, add or update focused scenarios in
  `docs/EDGE.md`
- Run and record verification evidence
- Keep unresolved real-session blockers in `docs/TODO.md`

## Deliverables

- Updated edge-case coverage entries with reproducible evidence
- Caveat updates where verification status changed

## Validation

- Use existing offscreen/live commands plus M15 real-session checks where available
- Record commands and environment details in issue progress comments

## Acceptance criteria

- Increased `Verified` coverage for targeted scenario groups
- Remaining gaps explicitly documented as blockers/dependencies (not implicit)
```

---

## Suggested sequencing on the board

1. Parent → **Defined**
2. Child 1 and Child 2 → **Defined/Development** (parallel if capacity allows)
3. Child 3 → after or overlapping with Child 1 (shared lifecycle boundaries)
4. Child 4 → after Child 3 stabilizes parser/task assumptions
5. Child 5 → continuous through all child issues
6. Child 6 → starts once behavior-affecting refactors settle

Use issue comments to log each completed unit of progress with:

- what changed,
- verification run,
- remaining work,
- relevant commit/PR links.
