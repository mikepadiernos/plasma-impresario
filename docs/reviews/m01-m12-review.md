# Milestone review: M01 to M12

**[Documentation](../README.md)** · **[Roadmap](../ROADMAP.md)** ·
**[Pending tasks](../TODO.md)** · **[Caveats](../CAVEATS.md)** ·
**[Performance](../performance.md)** · **[Accessibility](../accessibility.md)** ·
**[Plasma Opus design system](../integrations/plasma-opus-design-system.md)**

Review snapshot recorded on 2026-11-28.

## Scope and method

This review covers milestone delivery from **M01 through M12** and compares:

- planned milestone outcomes in the [roadmap](../ROADMAP.md),
- implemented behavior in the project [README](../../README.md#implemented-today),
- known limits in [caveats](../CAVEATS.md),
- pending environment gaps in [TODO](../TODO.md),
- quality evidence in [performance](../performance.md) and
  [accessibility](../accessibility.md).

It does not mark any additional roadmap feature complete.

## Delivery status by milestone

| Milestone | Delivery summary | Current quality signal | Remaining risk to close |
| --- | --- | --- | --- |
| **M01** KDE / Qt6 baseline | Build, install, renderer and smoke-test baseline delivered and merged | Stable in headless and container checks | Cross-distribution and protected-prefix install coverage remains in [TODO](../TODO.md#m01-release-gate-and-integration) |
| **M02** Shell, accounts, mailbox foundation | Multi-account shell, session restore, density and account lifecycle delivered | Good automated and synthetic-server coverage | Real Plasma-session and provider-account checks deferred to [M15](../ROADMAP.md#m15-real-plasma-session-verification) |
| **M03** Operations and folders | Triage actions, filters, grouping, folder management and undo delivered | Live destructive operation checks exist | Some operation edge behavior remains as [mail operations caveat](../CAVEATS.md#mail-operations) |
| **M04** Reading and conversation | Reader actions, conversation stepping, privacy prompts and compose flow delivered | Strong live IMAP evidence against disposable server | Inline PGP and some conversation limitations remain in [caveats](../CAVEATS.md#message-security) and [conversations](../CAVEATS.md#conversations) |
| **M05** Search and indexing | Cross-folder/account search, saved searches, offline index and results panel delivered | Query and indexing paths are broadly tested | Search semantics and coverage limits remain in [search caveat](../CAVEATS.md#search) |
| **M06** Desktop integration/providers | File handoff, desktop services, provider setup paths and KDE integration delivered | Significant implementation depth with guardrails | Most desktop-facing flows still require real-session verification in [M15](../ROADMAP.md#m15-real-plasma-session-verification) |
| **M07** Rules and notifications | Mail rules, account notifications and automation controls delivered | Feature complete in merged state | Rule scope and notification behavior limitations are tracked in [mail rules](../CAVEATS.md#mail-rules) and [new mail notifications](../CAVEATS.md#new-mail-notifications-and-activity) |
| **M08** Settings/workspaces | Workspace mapping, tabs, keyboard import/export and related settings delivered | Strong offscreen settings coverage | Activity/workspace and keymap caveats remain in [settings and workspaces](../CAVEATS.md#settings-and-workspaces), [mail tabs](../CAVEATS.md#mail-tabs), [vim mode](../CAVEATS.md#vim-mode-and-shared-shortcuts) |
| **M09** Themes and branding | App-local appearance engine, profile import/export/following and cross-app theme exchange delivered | Concrete code and format support in `UiUtils::Theme*` and `Gui::AppearanceManager` | Theme application caveats remain in [themes and appearance](../CAVEATS.md#themes-and-appearance) |
| **M10** Reliability/sync/notifications | Stabilization and reliability gate work merged | Workload baselines and caveat tracking are clear | Large-folder and VANISHED responsiveness limitations remain in [performance caveat](../CAVEATS.md#performance-and-resource-use) |
| **M11** Release readiness/polish | Release gate, audit docs and quality instrumentation merged | Documentation quality bar is high and reproducible | Release-gate scope caveat remains in [release gate scope](../CAVEATS.md#release-gate-scope) |
| **M12** Nextcloud and digital assets | Nextcloud files/share-link workflows merged | Live Nextcloud tests and release-gate runs recorded | Operational caveat remains in [nextcloud files and share links](../CAVEATS.md#nextcloud-files-and-share-links) |

## Cross-milestone assessment

### What is working well

- **Delivery discipline:** M01–M12 are merged with milestone-level evidence and
  caveat logging.
- **Architecture separation:** non-trivial behavior is covered in core/testable
  layers, and desktop-specific behavior is isolated.
- **Quality transparency:** limitations are explicit rather than hidden.
- **Cross-app theming foundation:** theme profile import/export and mapping for
  Plasma Opus already exist in code (`src/UiUtils/ThemeProfiles.cpp`).

### Main systemic gap

The largest remaining gap is **environment realism**: many workflows are verified
headless and against synthetic services but not yet in a real Plasma session.
This is already acknowledged by M15 and several caveats.

## Recommendations for improvements

Prioritized recommendations from highest leverage to lowest:

1. **Complete M15 as the immediate quality gate (P0).**
   Verify startup/login integration, notifications, activation tokens, KWallet,
   portal behavior and task-manager/tray parity in a real Plasma 6 session.

2. **Close release-gate blind spots (P0).**
   Expand gate coverage called out in [release gate scope](../CAVEATS.md#release-gate-scope):
   include formatting scope cleanup and any remaining excluded high-risk tests.

3. **Fix responsiveness for large VANISHED/removal bursts (P1).**
   Break long single-pass update work into smaller event-loop slices to avoid UI
   stalls in very large folders.

4. **Harden outbox/draft safety for attachments and duplicate Sent copies (P1).**
   Prioritize caveats in [persistent outbox](../CAVEATS.md#persistent-outbox) and
   [composing and sending](../CAVEATS.md#composing-and-sending).

5. **Unify OAuth token/session behavior across protocols (P1).**
   Reduce independent IMAP/SMTP token refresh drift before M13 expansion.

6. **Add a targeted real-provider verification matrix (P1).**
   Keep synthetic tests, but add small reproducible checks against at least one
   account per major provider path to validate discovery, OAuth, and failure UX.

7. **Adopt the shared Plasma Opus design-system contract (P1).**
   Use [the shared design system](../integrations/plasma-opus-design-system.md)
   as the source of truth for spacing, accent, radius, divider and profile
   compatibility.

8. **Push accessibility from “offscreen-valid” to “assistive-tech-verified” (P2).**
   Execute Orca + high-contrast + fractional scaling runs in real sessions.

9. **Strengthen translation readiness (P2).**
   Start incremental `.po` coverage for high-traffic surfaces and keep string
   consistency (`...` vs `…`) under translation-safe rules.

10. **Use milestone-level operational budgets in CI reports (P2).**
    Keep current workload tests and add trend reporting (not just pass/fail) for
    regression visibility over time.

## Design-system outcome for Plasma Opus sharing

A concrete shared design-system contract is now documented in:

- [Plasma Opus shared design system](../integrations/plasma-opus-design-system.md)

That document defines shared foundations, token semantics, file format
contracts, fallbacks and governance expectations for cross-app consistency.
