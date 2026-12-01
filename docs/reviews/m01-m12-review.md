# Milestone review: M01 to M12

**[Documentation](../README.md)** · **[Roadmap](../ROADMAP.md)** ·
**[Pending tasks](../TODO.md)** · **[Caveats](../CAVEATS.md)** ·
**[Performance](../quality/performance.md)** ·
**[Accessibility](../quality/accessibility.md)** ·
**[Plasma Opus design system](../integrations/plasma-opus-design-system.md)** ·
**[Refactor plan](refactor-plan.md)**

This page is a dated review of milestones M01 to M12 and the recommendations
that came out of it. The [roadmap](../ROADMAP.md) stays the source of truth for
milestone status, and [TODO](../TODO.md) for blocked work.

> [!NOTE]
> Review snapshot recorded on 2026-11-28, after that day's milestone renumber.
> Milestone numbers follow the current roadmap: **M14** is
> [real Plasma session verification](../ROADMAP.md#m14-real-plasma-session-verification)
> and **M15** is
> [Microsoft accounts and Exchange](../ROADMAP.md#m15-microsoft-accounts-and-exchange).
> The findings are not re-verified after the snapshot date.

**Legend:** ![Merged][merged] milestone merged into `main` at the snapshot
date.

## Scope and method

This review covers milestone delivery from **M01 through M12** and compares:

- planned milestone outcomes in the [roadmap](../ROADMAP.md),
- implemented behavior in the project [features list](../FEATURES.md),
- known limits in [caveats](../CAVEATS.md),
- pending environment gaps in [TODO](../TODO.md),
- quality evidence in [performance](../quality/performance.md) and
  [accessibility](../quality/accessibility.md).

It does not mark any additional roadmap feature complete.

## Delivery status by milestone

| Milestone                                   | Status            | Delivery summary                                                                                          | Current quality signal                                                             | Remaining risk to close                                                                                                                                                                                             |
| ------------------------------------------- | ----------------- | --------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **M01** KDE / Qt6 baseline                  | ![Merged][merged] | Build, install, renderer and smoke-test baseline delivered                                                | Stable in headless and container checks                                            | Cross-distribution and protected-prefix install coverage remains in [TODO](../TODO.md#m01-release-gate-and-integration)                                                                                             |
| **M02** Shell, accounts, mailbox foundation | ![Merged][merged] | Multi-account shell, session restore, density and account lifecycle delivered                             | Good automated and synthetic-server coverage                                       | Real Plasma session and provider-account checks deferred to [M14](../ROADMAP.md#m14-real-plasma-session-verification)                                                                                               |
| **M03** Operations and folders              | ![Merged][merged] | Triage actions, filters, grouping, folder management and undo delivered                                   | Live destructive-operation checks exist                                            | Some operation edge behavior remains in the [mail operations caveat](../CAVEATS.md#mail-operations)                                                                                                                 |
| **M04** Reading and conversation            | ![Merged][merged] | Reader actions, conversation stepping, privacy prompts and compose flow delivered                         | Strong live IMAP evidence against a disposable server                              | Inline PGP and some conversation limits remain in [message security](../CAVEATS.md#message-security) and [conversations](../CAVEATS.md#conversations)                                                               |
| **M05** Search and indexing                 | ![Merged][merged] | Cross-folder and cross-account search, saved searches, offline index and results panel delivered          | Query and indexing paths are broadly tested                                        | Search semantics and coverage limits remain in the [search caveat](../CAVEATS.md#search)                                                                                                                            |
| **M06** Desktop integration and providers   | ![Merged][merged] | File handoff, desktop services, provider setup paths and KDE integration delivered                        | Significant implementation depth with guardrails                                   | Most desktop-facing flows still need real-session verification in [M14](../ROADMAP.md#m14-real-plasma-session-verification)                                                                                         |
| **M07** Rules and notifications             | ![Merged][merged] | Mail rules, account notifications and automation controls delivered                                       | Feature complete in merged state                                                   | Rule scope and notification limits are tracked in [mail rules](../CAVEATS.md#mail-rules) and [new-mail notifications](../CAVEATS.md#new-mail-notifications-and-activity)                                            |
| **M08** Settings and workspaces             | ![Merged][merged] | Workspace mapping, tabs, keymap import and export and related settings delivered                          | Strong offscreen settings coverage                                                 | Activity, workspace and keymap caveats remain in [settings and workspaces](../CAVEATS.md#settings-and-workspaces), [mail tabs](../CAVEATS.md#mail-tabs) and [Vim mode](../CAVEATS.md#vim-mode-and-shared-shortcuts) |
| **M09** Themes and branding                 | ![Merged][merged] | App-local appearance engine, profile import, export and following, and cross-app theme exchange delivered | Concrete code and format support in `UiUtils::Theme*` and `Gui::AppearanceManager` | Theme application caveats remain in [themes and appearance](../CAVEATS.md#themes-and-appearance)                                                                                                                    |
| **M10** Reliability, sync, notifications    | ![Merged][merged] | Stabilization and reliability gate work delivered                                                         | Workload baselines and caveat tracking are clear                                   | Large-folder and `VANISHED` responsiveness limits remain in the [performance caveat](../CAVEATS.md#performance-and-resource-use)                                                                                    |
| **M11** Release readiness and polish        | ![Merged][merged] | Release gate, audit docs and quality instrumentation delivered                                            | Documentation quality bar is high and reproducible                                 | Release-gate scope caveat remains in [release gate scope](../CAVEATS.md#release-gate-scope)                                                                                                                         |
| **M12** Nextcloud and digital assets        | ![Merged][merged] | Nextcloud files and share-link workflows delivered                                                        | Live Nextcloud tests and release-gate runs recorded                                | Operational caveat remains in [Nextcloud files and share links](../CAVEATS.md#nextcloud-files-and-share-links)                                                                                                      |

## Cross-milestone assessment

### What is working well

- **Delivery discipline:** M01 to M12 are merged with milestone-level evidence
  and caveat logging.
- **Architecture separation:** non-trivial behavior is covered in core,
  testable layers, and desktop-specific behavior is isolated.
- **Quality transparency:** limitations are explicit rather than hidden.
- **Cross-app theming foundation:** theme profile import, export and mapping
  for Plasma Opus already exist in code (`src/UiUtils/ThemeProfiles.cpp`).

### Main systemic gap

> [!IMPORTANT]
> The largest remaining gap is **environment realism**: many workflows are
> verified headless and against synthetic services, but not yet in a real
> Plasma session. M14 and several caveats already acknowledge this.

## Recommendations for improvements

Prioritized recommendations, from highest leverage to lowest:

1. **Complete M14 as the immediate quality gate (P0).**
   Verify startup and login integration, notifications, activation tokens,
   KWallet, portal behavior and task-manager and tray parity in a real
   Plasma 6 session.

2. **Close release-gate blind spots (P0).**
   Expand gate coverage called out in
   [release gate scope](../CAVEATS.md#release-gate-scope): include formatting
   scope cleanup and any remaining excluded high-risk tests.

3. **Fix responsiveness for large `VANISHED` and removal bursts (P1).**
   Break long single-pass update work into smaller event-loop slices to avoid
   UI stalls in very large folders.

4. **Harden outbox and draft safety for attachments and duplicate Sent copies
   (P1).** Prioritize caveats in
   [persistent outbox](../CAVEATS.md#persistent-outbox) and
   [composing and sending](../CAVEATS.md#composing-and-sending).

5. **Unify OAuth token and session behavior across protocols (P1).**
   Reduce independent IMAP and SMTP token refresh drift before the M15
   Microsoft accounts work.

6. **Add a targeted real-provider verification matrix (P1).**
   Keep synthetic tests, but add small reproducible checks against at least
   one account per major provider path to validate discovery, OAuth and
   failure UX.

7. **Adopt the shared Plasma Opus design-system contract (P1).**
   Use [the shared design system](../integrations/plasma-opus-design-system.md)
   as the source of truth for spacing, accent, radius, divider and profile
   compatibility.

8. **Push accessibility from "offscreen-valid" to "assistive-tech-verified"
   (P2).** Run Orca, high-contrast and fractional-scaling checks in real
   sessions.

9. **Strengthen translation readiness (P2).**
   Start incremental `.po` coverage for high-traffic surfaces and keep string
   consistency (`...` versus `…`) under translation-safe rules.

10. **Use milestone-level operational budgets in CI reports (P2).**
    Keep current workload tests and add trend reporting, not just pass or
    fail, for regression visibility over time.

## Design-system outcome for Plasma Opus sharing

A concrete shared design-system contract is documented in
[Plasma Opus shared design system](../integrations/plasma-opus-design-system.md).
It defines shared foundations, token semantics, file format contracts,
fallbacks and governance expectations for cross-app consistency.

The follow-up code work from this review is tracked in the
[refactor plan](refactor-plan.md) and its
[GitHub issues](refactor-issue-drafts.md).

[merged]: https://img.shields.io/badge/Merged-8250df
