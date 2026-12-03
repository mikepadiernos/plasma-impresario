# Pending tasks

**[Documentation](README.md)** · **[Roadmap](ROADMAP.md)** ·
**[Bugs](BUGS.md)** · **[Caveats](CAVEATS.md)** · **[Edge cases](EDGE.md)** ·
**[Contributing](../CONTRIBUTING.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

This log is the single place for unfinished work, blockers, pending board
actions and resumable handoffs; other documents link here instead of repeating
the details.

As of 2026-11-29, issue statuses match the
[project board](https://github.com/users/mikepadiernos/projects/4) and `gh`.
Dated records keep the facts and milestone numbers in use when they were
written.

**Legend:** board ![Backlog][backlog] · ![Defined][defined] ·
![Development][development] · ![Review][review] · ![Completed][completed] ·
![Merged][merged]; tasks ![Done][done] · ![In progress][in-progress] ·
![Planned][planned] · ![Blocked][blocked]; decisions ![Decided][decided]

> [!IMPORTANT]
>
> Confirm the current issue and project status before acting. An issue is done
> only when its board status is ![Completed][completed] or ![Merged][merged].
> ![Review][review] is not done, and ![Completed][completed] does not mean
> merged into `main`.

## Contents

- [Backlog](#backlog)
- [In progress](#in-progress)
  - [Blocked milestones](#blocked-milestones)
  - [Active work](#active-work)
  - [Caveats in review](#caveats-in-review)
  - [M13.02 shell and interaction](#m1302-shell-and-interaction)
  - [M13 refinements handoff](#m13-refinements-handoff)
  - [Merged milestones with open caveats](#merged-milestones-with-open-caveats)
- [Pending board actions](#pending-board-actions)
- [Pending verification](#pending-verification)
  - [M01 release gate and integration](#m01-release-gate-and-integration)
  - [M02 shell and account foundation](#m02-shell-and-account-foundation)
  - [M14 real Plasma session
    verification](#m14-real-plasma-session-verification)
- [Refactor work](#refactor-work)
  - [Refactor test failures and
    pitfalls](#refactor-test-failures-and-pitfalls)
  - [Refactor issue creation and board
    setup](#refactor-issue-creation-and-board-setup)
- [Board and issue handoffs](#board-and-issue-handoffs)
  - [M15 Microsoft milestone](#m15-microsoft-milestone)
  - [Milestone feature-issue
    synchronization](#milestone-feature-issue-synchronization)
- [Resolved handoffs](#resolved-handoffs)

## Backlog

General tasks that are not tied to a single milestone.

- [ ] Validate the [initial compatibility target](philosophy/compatibility.md)
      with a complete reader and desktop session before declaring release
      support
- [ ] Define the minimum viable account and mailbox acceptance scenarios
- [ ] Verify the main window, message list and preview layout in an end-to-end
      flow
- [ ] Add implementation-backed acceptance criteria to planned notification,
      search and mailbox-organization features

## In progress

Work that is active, blocked or waiting on follow-ups. A merged milestone stays
here only while it has open caveats or verification handoffs.

### Blocked milestones

| Milestone                                                                                                    | Board               | Waiting on                                                                                                                                                                                               |
| ------------------------------------------------------------------------------------------------------------ | ------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| M14 Real Plasma session verification ([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319)) | ![Defined][defined] | ![Blocked][blocked] A real Plasma session, KWallet, a provider account and Ubuntu with KDE Frameworks 6.26.0 or newer; see [M14](#m14-real-plasma-session-verification)                                  |
| M15 Microsoft accounts and Exchange ([#388](https://github.com/mikepadiernos/plasma-impresario/issues/388))  | ![Backlog][backlog] | ![Blocked][blocked] The Microsoft app registration ([#396](https://github.com/mikepadiernos/plasma-impresario/issues/396)) needs the maintainer; see [M15 Microsoft milestone](#m15-microsoft-milestone) |

### Active work

| Work                                                                                                                                                                                                                                             | Board                       | State                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                  |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | --------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| Refactor tracking ([#518](https://github.com/mikepadiernos/plasma-impresario/issues/518)) and phases [#519](https://github.com/mikepadiernos/plasma-impresario/issues/519)–[#524](https://github.com/mikepadiernos/plasma-impresario/issues/524) | ![Development][development] | ![In progress][in-progress] Phase 1 merged in [PR #545](https://github.com/mikepadiernos/plasma-impresario/pull/545), Phase 2 in [PR #538](https://github.com/mikepadiernos/plasma-impresario/pull/538), Phase 3 in [PR #547](https://github.com/mikepadiernos/plasma-impresario/pull/547), Phase 4 in [PR #549](https://github.com/mikepadiernos/plasma-impresario/pull/549) and Phase 5 in [PR #550](https://github.com/mikepadiernos/plasma-impresario/pull/550); #519 to #523 are ![Merged][merged]; Phase 6 ([#524](https://github.com/mikepadiernos/plasma-impresario/issues/524)) is in ![Development][development], waiting on [real-session checks](#refactor-phase-6-real-session-remainder). Follow-ups [#546](https://github.com/mikepadiernos/plasma-impresario/issues/546) (Phase 3 marker) and [#548](https://github.com/mikepadiernos/plasma-impresario/issues/548) (sequence-set expansion) are in ![Backlog][backlog]. #518 is in ![Development][development] since 2026-11-28. Builds run in the dev container; see [test failures and pitfalls](#refactor-test-failures-and-pitfalls). Plan: [refactor plan](reviews/refactor-plan.md)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                             |
| M13 Refinements on `feature/m13-refinements`, with [#498](https://github.com/mikepadiernos/plasma-impresario/issues/498) keymap exchange merged into it from `caveat/498-opus-keymaps`                                                           | ![Development][development] | ![In progress][in-progress] Held from `main` until every M13 item is checked, by the maintainer's decision; draft [PR #560](https://github.com/mikepadiernos/plasma-impresario/pull/560) stays unmerged. M13.01 ([#60](https://github.com/mikepadiernos/plasma-impresario/issues/60)): [#143](https://github.com/mikepadiernos/plasma-impresario/issues/143)–[#146](https://github.com/mikepadiernos/plasma-impresario/issues/146), [#18](https://github.com/mikepadiernos/plasma-impresario/issues/18), [#147](https://github.com/mikepadiernos/plasma-impresario/issues/147), [#148](https://github.com/mikepadiernos/plasma-impresario/issues/148), [#483](https://github.com/mikepadiernos/plasma-impresario/issues/483), [#17](https://github.com/mikepadiernos/plasma-impresario/issues/17), [#19](https://github.com/mikepadiernos/plasma-impresario/issues/19), [#16](https://github.com/mikepadiernos/plasma-impresario/issues/16), [#142](https://github.com/mikepadiernos/plasma-impresario/issues/142) and [#20](https://github.com/mikepadiernos/plasma-impresario/issues/20) are Completed, so every M13.01 item is checked and #60 has its target date, 2026-12-01; #60 stays open until M13 merges. M13.08 ([#27](https://github.com/mikepadiernos/plasma-impresario/issues/27)): [#553](https://github.com/mikepadiernos/plasma-impresario/issues/553)–[#556](https://github.com/mikepadiernos/plasma-impresario/issues/556) and [#188](https://github.com/mikepadiernos/plasma-impresario/issues/188)–[#196](https://github.com/mikepadiernos/plasma-impresario/issues/196) are Completed, and every M13.08 item is checked. Settings gaps not validated by tests or a Plasma session are listed in [EDGE](EDGE.md) and wait for M14. M13.02 through M13.07 and the open M13.09 items are next. The criteria issues [#201](https://github.com/mikepadiernos/plasma-impresario/issues/201), [#203](https://github.com/mikepadiernos/plasma-impresario/issues/203) and [#204](https://github.com/mikepadiernos/plasma-impresario/issues/204)–[#213](https://github.com/mikepadiernos/plasma-impresario/issues/213) are Completed; their parents stay in Development until merge. See [M13 refinements handoff](#m13-refinements-handoff). #498 stays in Development for its reader, action and status-bar limitations. To resume: finish M13, then merge the branch into `main` and move #498 only once those limitations are resolved |
| Design-system profile interop with Plasma Opus ([#531](https://github.com/mikepadiernos/plasma-impresario/issues/531))                                                                                                                           | ![Defined][defined]         | ![In progress][in-progress] The offscreen exchange with Plasma Opus's own code passes ([#19](https://github.com/mikepadiernos/plasma-impresario/issues/19), [cross-repository checks](integrations/plasma-opus-design-system.md#cross-repository-checks)); open until the Plasma Opus contract page links back, a change in that repository                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            |
| Documentation                                                                                                                                                                                                                                    | —                           | ![In progress][in-progress] Keep the roadmap and these documents synchronized with project-board decisions; see [issue synchronization](#milestone-feature-issue-synchronization)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                      |

### Caveats in review

[#362](https://github.com/mikepadiernos/plasma-impresario/issues/362) stays in
![Review][review] until its later-milestone items merge; see [M02 open
follow-ups](#open-follow-ups).
[#264](https://github.com/mikepadiernos/plasma-impresario/issues/264) moved to
![Merged][merged] and was closed as completed on 2026-11-29, because its
follow-ups #302 and #303 are merged.

| Caveat                                                                                                          | Board             | Remaining items                                                                                                                                                                                                                                                                                                                                                                                                                                          |
| --------------------------------------------------------------------------------------------------------------- | ----------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [#362](https://github.com/mikepadiernos/plasma-impresario/issues/362) [OAuth sign-in](CAVEATS.md#oauth-sign-in) | ![Review][review] | [#397](https://github.com/mikepadiernos/plasma-impresario/issues/397) and [#398](https://github.com/mikepadiernos/plasma-impresario/issues/398) (M15, ![Backlog][backlog]); [#317](https://github.com/mikepadiernos/plasma-impresario/issues/317) (M14, ![Defined][defined]); [#428](https://github.com/mikepadiernos/plasma-impresario/issues/428) and [#429](https://github.com/mikepadiernos/plasma-impresario/issues/429) (M13, ![Backlog][backlog]) |

### M13.02 shell and interaction

Project [#21](https://github.com/mikepadiernos/plasma-impresario/issues/21),
branch `feature/m13-refinements`, checked against the board on 2026-12-01.
One M13.02 roadmap item is checked (#562); 13 items remain open, and the roadmap
entry is in [ROADMAP](ROADMAP.md) under M13.02. Most recent work is on
[#486](https://github.com/mikepadiernos/plasma-impresario/issues/486)
(commit `670c6d27`), before M14.

| Issue                                                                                                           | Board                       | Verified in the container                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                              | Remaining                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                             |
| --------------------------------------------------------------------------------------------------------------- | --------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [#151](https://github.com/mikepadiernos/plasma-impresario/issues/151) toolbars and customization                | ![Development][development] | Navigation toolbar on the window edges (`bead067c`), placement test (`daab1cd6`), settings doc (`48744a9e`); settings-dialog control (`b14de9b3`) with test `navigationToolbarSettingAppliesWithoutRestart` (`128b6a4f`), which fails when the `Window.cpp` change is reverted; full-height placement at the left and right edges (`6cda5b5a`) with test `navigationToolbarFullHeight` (`1f05fe77`), offscreen only; side-column placement at the four column positions (`4fa1a96f`), settings control (`6853b6c0`), tests `navigationToolbarInSideColumn` and `navigationToolbarColumnSurvivesRestart` (`37e6c791`); mail and utility spacer test `mainToolbarSpacerPushesUtilityItemsToTheFarEnd` (`d29d92dd`); `test_MainWindowShell` passes 39 of 39, `test_Appearance` 15 of 15 and `test_SettingsDialog` 39 of 39; full `ctest -E PGP` passes 279 of 279 in the container after `670c6d27`; progress comment [7365208468](https://github.com/mikepadiernos/plasma-impresario/issues/151#issuecomment-7365208468) | Blocked on a maintainer decision (see [#151 blocker](#151-blocker)): Opus-style mixed toolbar items and a shared customization mode; the one-at-a-time layout falls back to the window edge; side-column overflow is a documented decision, not a fix: the horizontal toolbar needs 476 px against the 256 px default column at a 1400 px window, so Move to Folder, the network indicator and the main menu are hidden and not listed in the extension menu ([#486](https://github.com/mikepadiernos/plasma-impresario/issues/486) finding). A vertical orientation or a wider default column changes the #151 column design, so it is left to the mixed-items work; overflowed menu buttons cannot be opened there, a gap recorded by the expected-failure test `sideColumnOverflowListsHiddenMenuButtons` (see [#151 blocker](#151-blocker)); real-session check of full height in [M14](#m14-real-plasma-session-verification)                    |
| [#486](https://github.com/mikepadiernos/plasma-impresario/issues/486) icon menu corner marker                   | ![Development][development] | Keyboard opening with Alt+Down and the context-menu key (`c907d9d6`); enabled markers keep contrast with an accent-matched fill and follow layout direction (`c540f987`, tests `menuMarkerKeepsContrastWithItsFill` and `menuMarkerCornerFollowsLayoutDirection` in `test_Appearance`); the accessible description is required to say that a menu is available (`menuMarkerReplacesTheArrow`, negative check fails at the wording assertion); progress comments [7334165294](https://github.com/mikepadiernos/plasma-impresario/issues/486#issuecomment-7334165294) and [7364719880](https://github.com/mikepadiernos/plasma-impresario/issues/486#issuecomment-7364719880); `navigationToolbarMenuMarkersInEveryPlacement` (`077b216c`) checks each visible marked button in all ten navigation placements, and removing the compose marker call makes it fail; spec entry in `670c6d27`                                                                                                                              | Column placements show two of five marked buttons at the default width, until the #151 overflow changes; right-to-left is unit-tested only; the criteria's "edge away from the free side" wording needs a maintainer decision (see comment 7364719880). Stays In Development                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                          |
| [#487](https://github.com/mikepadiernos/plasma-impresario/issues/487) sync with Plasma Opus                     | ![Development][development] | Followed theme file applied on start and after each save, including atomic saves; a deleted or invalid file keeps the appearance (`6fbbdc6f`, `test_FollowedThemeWatcher` 10 of 10); Themes settings name Plasma Opus on the label, button and dialog (`c0581c09`, `test_SettingsDialog` 39 of 39); fallback explained in the Profiles tab (`198c8244`); progress comments [7334211488](https://github.com/mikepadiernos/plasma-impresario/issues/487#issuecomment-7334211488) and [7345246243](https://github.com/mikepadiernos/plasma-impresario/issues/487#issuecomment-7345246243)                                                                                                                                                                                                                                                                                                                                                                                                                                 | Themes note and integration doc limits done; the caveat is [#564](https://github.com/mikepadiernos/plasma-impresario/issues/564) (see [#487 limits](#487-followed-theme-file-limits)); the 100 and 200 percent comparison on the same Plasma theme needs [M14](#m14-real-plasma-session-verification)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                 |
| [#562](https://github.com/mikepadiernos/plasma-impresario/issues/562) accordion headers                         | ![Merged][merged]           | Merged to `main` as `4434ba86` (feature) and `5226d6b6` (tests); Start 2026-11-30, Target 2026-11-30                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   | None                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                  |
| [#149](https://github.com/mikepadiernos/plasma-impresario/issues/149) navigation, panes, density and focus      | ![Development][development] | Focus slice (`Appearance/FocusLayout`) in commit `60e815d7`: `focusLayoutKeepsReadingAndCyclesVisiblePanes` checks that both side columns are hidden, the list and reader are on screen, and F6 from the list visits only visible panes, including the reader, and returns within 12 steps; `focusLayoutOffKeepsSideColumns` checks that the folder tree is visible with the flag off. Removing the `!m_focusLayout` term from the coordinator predicate in `Window.cpp` makes the first test fail at the side-column assertion. `test_MainWindowShell` passes 38 of 38 in the container after `60e815d7`                                                                                                                                                                                                                                                                                                                                                                                                              | Folder reach in Focus is an open design decision. The folder tree and account sidebar sit in hidden columns, and `action_focus_mailbox_tree` (`Window.cpp`) moves focus to the hidden tree, so the next F6 skips it and there is no visible route back to folders. Options for the maintainer: reveal the folder column while it has focus, or add a visible switch. Not asserted, because the repo has no expected-failure precedent. Changing Focus at runtime is untested: `applyApplicationSettings()` is not a slot, and a second `MainWindow` in one process asserts in `ShortcutHandler`. Density and the rest of the umbrella remain open, with [#152](https://github.com/mikepadiernos/plasma-impresario/issues/152), [#153](https://github.com/mikepadiernos/plasma-impresario/issues/153), [#306](https://github.com/mikepadiernos/plasma-impresario/issues/306) and [#307](https://github.com/mikepadiernos/plasma-impresario/issues/307) |
| [#150](https://github.com/mikepadiernos/plasma-impresario/issues/150) pane sizes and focus across restarts      | ![Development][development] | Started 2026-12-01. `panesSurviveRestart` restarts `MainWindow` and checks open-pane sizes and menu bar visibility. `collapsedColumnsSurviveRestart` checks that a side column dragged to zero stays collapsed (`ShellLayoutCoordinator::saveExtents` writes the `shellLeftColumnCollapsed`, `shellRightColumnCollapsed` and `shellFooterCollapsed` flags, and the last open extent is kept). Both pass. Keyboard focus is saved in the `focusedPane` key inside the width-keyed group and restored once at startup (commit `dc47291e`); `focusPaneSurvivesRestart` passes, and removing the restore makes it fail                                                                                                                                                                                                                                                                                                                                                                                                     | Real-session focus behavior, including the window manager's focus handling, is pending [M14](#m14-real-plasma-session-verification). Offscreen tests only verify the saved key and restore                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            |
| [#152](https://github.com/mikepadiernos/plasma-impresario/issues/152) keyboard-only navigation                  | ![Defined][defined]         | Not started                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            | Keyboard-only walk-through, visible focus and focus restoration after dialogs and actions                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                             |
| [#153](https://github.com/mikepadiernos/plasma-impresario/issues/153) narrow windows and display scales         | ![Defined][defined]         | Not started                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            | Compact, comfortable and focus modes at narrow sizes; display-scale checks need a real session                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        |
| [#154](https://github.com/mikepadiernos/plasma-impresario/issues/154) menu and toolbar sync                     | ![Defined][defined]         | Not started                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            | Actions follow the active account, folder and selection, including during refresh                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                     |
| [#155](https://github.com/mikepadiernos/plasma-impresario/issues/155) customization survives default changes    | ![Defined][defined]         | Not started                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            | Customized menus, toolbars, shortcuts and layouts must survive new defaults and new actions                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                           |
| [#156](https://github.com/mikepadiernos/plasma-impresario/issues/156) display changes                           | ![Defined][defined]         | Not started                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            | Usable visible position after display changes, without overriding the window manager                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                  |
| [#157](https://github.com/mikepadiernos/plasma-impresario/issues/157) long translations, RTL and reduced motion | ![Defined][defined]         | Not started                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            | Controls with long strings, right-to-left layouts and reduced-motion preferences                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                      |
| [#306](https://github.com/mikepadiernos/plasma-impresario/issues/306) designed header                           | ![Defined][defined]         | Not started                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            | Search with scope, compose, account switcher and connection status; overflow menu for narrow windows; F6 and Shift+F6 cycling                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                         |
| [#307](https://github.com/mikepadiernos/plasma-impresario/issues/307) sliding and floating panels               | ![Defined][defined]         | Not started                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            | Sliding panels that close with Escape; floating panels that remember position; drag between regions in customization mode, with View > Embedded Panels as the keyboard path                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                           |

**Resume steps**

1. Confirm the board and issue status with `gh` before acting, and move items
   only forward.
2. #151 is blocked on a maintainer decision about customization mode; see
   [#151 blocker](#151-blocker). Side-column and full-height placement are in
   place, and the real-session check of full height is in M14. #486's
   side-column checks can run now that the placement exists.
3. For #487, the limits are accepted for M13 and documented. There is no
   Opus-only opt-in. The directory-watch follow-up is
   [#564](https://github.com/mikepadiernos/plasma-impresario/issues/564) in
   Backlog, and the 100 and 200 percent comparison stays pending until M14.
4. For #150, open-pane sizes and collapsed side columns are covered by
   `panesSurviveRestart` and `collapsedColumnsSurviveRestart`. Focus stays open
   until it has a saved target and a restart test.
5. For #149, the Focus slice is covered by `focusLayoutKeepsReadingAndCyclesVisiblePanes` and
   `focusLayoutOffKeepsSideColumns`. Before #149 can move to Review, the maintainer must
   choose how keyboard focus reaches folders in Focus (see the #149 row), and the rest of
   the umbrella must be finished or split out. Real-session focus is checked in M14.

**Implementation notes**

- `applyApplicationSettings()` runs only from the settings dialog; startup
  placement is in `applySizesAndState()`.
- Menu tests must close the menu with a queued call from `aboutToShow`.
  `QToolButton::showMenu()` runs a blocking `QMenu::exec` loop, so a test
  without the close hangs for 300 seconds.
- `src/Gui/Window.cpp` is a decomposition target. Put new followed-theme or
  placement logic in a helper, not in more `MainWindow` orchestration.
- Side-column overflow (#151): measured offscreen on 2026-12-02 with a temporary
  diagnostic that was reverted. In `left-column-top` at 1400 by 800, the
  toolbar is 256 px wide with a 476 px size hint, and all five marked buttons are
  visible in the non-column placements. The decision keeps the horizontal
  toolbar and the overflow. The test asserts markers on the buttons shown, not
  that every marked button is shown.
  At that width, Move to Folder, the network indicator and the main menu are
  hidden and are not listed in the extension menu, which lists only the plain
  actions (flag, junk, not junk, archive). Their menus cannot be opened from
  the side column. Move to Folder stays in the message menu. Whether the main
  menu and the network indicator have another route is not checked.
  `sideColumnOverflowListsHiddenMenuButtons` records this as an expected
  failure with `QEXPECT_FAIL`, and it flips to an unexpected pass when fixed.
- Full-height placement (#151): `QMainWindow::setStatusBar()` hides and
  `deleteLater()`s the bar it replaces, so `placeStatusBar()` builds a new bar
  and moves the permanent items (`statusItems`) into it. `MainWindow` keeps the
  bar in `m_statusBar` and does not call `QMainWindow::statusBar()` in
  full-height paths, because that would create a second bar.
- Transient `showMessage()` text is lost when the placement changes, because
  the replacement bar starts empty. The permanent items survive. Not covered by
  a test yet.

#### #151 blocker

Blocked on a maintainer decision about the customization model. This is a
design question shared with [#306](https://github.com/mikepadiernos/plasma-impresario/issues/306)
and [#307](https://github.com/mikepadiernos/plasma-impresario/issues/307), not a
code defect. Three items remain:

- **Customization mode (decision needed).** The issue asks for mixed toolbar
  items and a shared customization mode. #307 drags panels between regions in
  customization mode, with View > Embedded Panels as the keyboard path. Options
  for the entry point are a View menu item such as "Customize Toolbars" with
  drag handles, or a dialog. The maintainer must also say whether mixed items
  come before customization.
- **Overflow menus (verified gap).** The menu-bearing buttons that overflow in
  the side column are hidden and missing from the extension menu, so they
  cannot be opened there. The expected-failure test above records the gap. The
  fix is a presentation choice, not a code defect alone. Option A: make each
  menu-bearing control a `QAction` with `setMenu()`, so the extension lists it
  as a submenu; this keeps the horizontal toolbar. Option B: a wider default
  column, which changes the #151 column design. Recommendation: A, since it
  stays inside the decision already made. Confirm with the maintainer along
  with the customization model.
- **Mail and utility separation (verified).** The expanding spacer in
  `m_mainToolbar` (`mainToolbarSpacer`) pushes the utility items to the far
  end. `mainToolbarSpacerPushesUtilityItemsToTheFarEnd` in
  `test_MainWindowShell` checks that the move button ends before the spacer,
  that the spacer is at least 100 px wide, and that the last visible item
  reaches the toolbar's far edge. Removing the spacer's `addWidget` call makes
  it fail at the far-edge assertion.

After the decision, record it here and in the spec, then fix the overflow gap
so `sideColumnOverflowListsHiddenMenuButtons` turns into an unexpected pass.
#151 stays in Development until the mixed items and customization mode are
verified in the container.

#### #487 followed theme file limits

Found by reading `src/UiUtils/FollowedThemeWatcher.cpp`; the cases below are not covered by `test_FollowedThemeWatcher`:

- A file that is missing when it is followed is not picked up if it appears
  later. The watcher does not watch the file's directory, so a file created
  after it was followed is ignored until it is followed again or the app
  restarts.
- A deleted file is logged and keeps the appearance in use. If it is recreated,
  it is not followed again until the file is followed again. Choosing the same
  path a second time is a no-op, so stop following first, then follow the file.
- Atomic saves (write a temporary file, then rename it over the original) are
  followed, because the path is added back to the watcher after each change.
- Acceptance covers both Impresario and Plasma Opus profile formats. Whether an
  Opus-only opt-in is wanted is an owner decision.

Decision record:

1. **Accepted for M13.** The limits above are documented in the Themes
   settings and in `docs/integrations/plasma-opus-design-system.md`. No
   Opus-only opt-in was added.
2. **Filed as a follow-up.** Watching the file's directory, so that a file
   created later is followed, is tracked as
   [#564](https://github.com/mikepadiernos/plasma-impresario/issues/564). It
   adds directory events and needs its own test. The caveat is described in
   [CAVEATS](CAVEATS.md#followed-theme-files).

### M13 refinements handoff

Milestone [#15](https://github.com/mikepadiernos/plasma-impresario/issues/15)
is in ![Development][development] on `feature/m13-refinements`. Draft
[PR #560](https://github.com/mikepadiernos/plasma-impresario/pull/560) stays
open and unmerged. Roadmap count on 2026-12-02: 39 of 90
items are checked and 51 are open. M13 is not complete. [M14](#m14-real-plasma-session-verification)
was not started in this pass and must not be started until M13 is finished.

The M13.02 blockers and resume steps are in
[M13.02 shell and interaction](#m1302-shell-and-interaction) and are not
repeated here.

**Criteria completed on the branch**

| Issues                                                                                                                                          | Parent                                                              | Criteria commit | File                                 |
| ----------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------- | --------------- | ------------------------------------ |
| [#201](https://github.com/mikepadiernos/plasma-impresario/issues/201) and [#203](https://github.com/mikepadiernos/plasma-impresario/issues/203) | [#28](https://github.com/mikepadiernos/plasma-impresario/issues/28) | `a1e91beb`      | `08-desktop-services-and-assets.md`  |
| [#204](https://github.com/mikepadiernos/plasma-impresario/issues/204)–[#208](https://github.com/mikepadiernos/plasma-impresario/issues/208)     | [#29](https://github.com/mikepadiernos/plasma-impresario/issues/29) | `990c7536`      | `09-calendar-and-contacts.md`        |
| [#209](https://github.com/mikepadiernos/plasma-impresario/issues/209)–[#213](https://github.com/mikepadiernos/plasma-impresario/issues/213)     | [#30](https://github.com/mikepadiernos/plasma-impresario/issues/30) | `41d2a457`      | `10-notes-journal-and-workspaces.md` |

These issues are Completed and closed. Parents #28, #29 and #30 stay in
Development until the branch merges. #29 and #30 have target date 2026-12-01
because all their items are checked. #28 has no target date yet because
#197 and #199 to #200 remain open.

**Open items**

| Subsection                                  | Parent                                                              | Open items                                                                                                                                                                                                                                                                                                                                                       | Blocker or next step                                                                                                                               |
| ------------------------------------------- | ------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------- |
| M13.02 shell and interaction                | [#21](https://github.com/mikepadiernos/plasma-impresario/issues/21) | 14 roadmap items                                                                                                                                                                                                                                                                                                                                                 | See [M13.02 shell and interaction](#m1302-shell-and-interaction).                                                                                  |
| M13.03 accounts, sync and storage           | [#22](https://github.com/mikepadiernos/plasma-impresario/issues/22) | [#158](https://github.com/mikepadiernos/plasma-impresario/issues/158)–[#162](https://github.com/mikepadiernos/plasma-impresario/issues/162), [#382](https://github.com/mikepadiernos/plasma-impresario/issues/382), [#428](https://github.com/mikepadiernos/plasma-impresario/issues/428), [#429](https://github.com/mikepadiernos/plasma-impresario/issues/429) | #428 and #429 are also covered by caveat [#362](https://github.com/mikepadiernos/plasma-impresario/issues/362) (OAuth sign-in). Parent is Defined. |
| M13.04 mail organization and triage         | [#23](https://github.com/mikepadiernos/plasma-impresario/issues/23) | [#163](https://github.com/mikepadiernos/plasma-impresario/issues/163)–[#169](https://github.com/mikepadiernos/plasma-impresario/issues/169), [#383](https://github.com/mikepadiernos/plasma-impresario/issues/383)                                                                                                                                               | Parent is Defined.                                                                                                                                 |
| M13.05 reading, composition and attachments | [#24](https://github.com/mikepadiernos/plasma-impresario/issues/24) | [#170](https://github.com/mikepadiernos/plasma-impresario/issues/170)–[#175](https://github.com/mikepadiernos/plasma-impresario/issues/175)                                                                                                                                                                                                                      | Parent is Defined.                                                                                                                                 |
| M13.06 search, sorting and automation       | [#25](https://github.com/mikepadiernos/plasma-impresario/issues/25) | [#176](https://github.com/mikepadiernos/plasma-impresario/issues/176)–[#180](https://github.com/mikepadiernos/plasma-impresario/issues/180)                                                                                                                                                                                                                      | Parent is Defined.                                                                                                                                 |
| M13.07 security and privacy                 | [#26](https://github.com/mikepadiernos/plasma-impresario/issues/26) | [#181](https://github.com/mikepadiernos/plasma-impresario/issues/181)–[#187](https://github.com/mikepadiernos/plasma-impresario/issues/187), [#533](https://github.com/mikepadiernos/plasma-impresario/issues/533)                                                                                                                                               | Parent is Defined.                                                                                                                                 |
| M13.09 desktop, services and assets         | [#28](https://github.com/mikepadiernos/plasma-impresario/issues/28) | [#197](https://github.com/mikepadiernos/plasma-impresario/issues/197), [#199](https://github.com/mikepadiernos/plasma-impresario/issues/199), [#200](https://github.com/mikepadiernos/plasma-impresario/issues/200)                                                                                                                                              | Defined. Criteria and refinement work; the real-session checks that were in this subsection are in [M14](#m14-real-plasma-session-verification).   |

**Pre-existing test failures on the M13 branch**

Checked in the dev container with `ctest -E PGP` on 2026-12-02: 276 of 279
pass. None of these three comes from the #150 focus change. Each one is separate
scoped work and must not be fixed inside an unrelated M13 change.

| Test                                              | Cause                                                                        | Resume          |
| ------------------------------------------------- | ---------------------------------------------------------------------------- | --------------- |
| `test_MainWindowAccounts_focusFollowsScreenOrder` | Known, [#540](https://github.com/mikepadiernos/plasma-impresario/issues/540) | Resolve in #540 |
| `test_Imap_HeaderBackfill`                        | Known, [#539](https://github.com/mikepadiernos/plasma-impresario/issues/539) | Resolve in #539 |
| `test_ApplicationIconInstall`                     | Known, [#541](https://github.com/mikepadiernos/plasma-impresario/issues/541) | Resolve in #541 |

**Resume steps**

1. Confirm the board and issue status with `gh` before acting, and move items
   only forward.
2. Finish M13.02 first, then M13.03 to M13.07 and the open M13.09 items, in
   roadmap order.
3. Keep #197, #199 and #200 open until their criteria and implementation work is
   complete. #198 and #202 moved to M14 on 2026-12-02 and need a real Plasma
   session; this pass does not claim any of them as verified.
4. Keep draft [PR #560](https://github.com/mikepadiernos/plasma-impresario/pull/560)
   unmerged until every M13 item is checked and the maintainer decides to merge.

**Notes**

- #27 (M13.08) and #60 (M13.01) have target date 2026-12-01 because every item
  under them is checked. Both stay in Development until merge.
- Each criteria issue has a review comment that links its criteria anchor and
  this section.
- M14 is not started. #198 and #202 moved there from M13.09 on 2026-12-02; see
  [the move](#m1309-items-moved-to-m14).

### Merged milestones with open caveats

Every milestone below is ![Merged][merged] with all roadmap items checked. The
caveats listed are open in ![Backlog][backlog] unless noted; their limits and
recommendations are in [caveats](CAVEATS.md).

| Milestone                                                                                                              | Merged in                                                                                                                                               | Open follow-ups                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                |
| ---------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| M01 KDE / Qt 6 compatibility baseline ([#1](https://github.com/mikepadiernos/plasma-impresario/issues/1))              | Several PRs, [#225](https://github.com/mikepadiernos/plasma-impresario/pull/225) to [#235](https://github.com/mikepadiernos/plasma-impresario/pull/235) | Installs at protected system prefixes and on distribution families other than CachyOS; see the [M01 release gate](#m01-release-gate-and-integration)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                           |
| M02 Shell, accounts and mailbox foundation ([#4](https://github.com/mikepadiernos/plasma-impresario/issues/4))         | [PR #363](https://github.com/mikepadiernos/plasma-impresario/pull/363)                                                                                  | Caveat [#362](https://github.com/mikepadiernos/plasma-impresario/issues/362) in ![Review][review]; see [caveats in review](#caveats-in-review). [#262](https://github.com/mikepadiernos/plasma-impresario/issues/262) and [#264](https://github.com/mikepadiernos/plasma-impresario/issues/264) are ![Merged][merged]                                                                                                                                                                                                                                                                                                                                                                                                                                                                                          |
| M03 Mail operations, sorting and folder management ([#5](https://github.com/mikepadiernos/plasma-impresario/issues/5)) | [PR #440](https://github.com/mikepadiernos/plasma-impresario/pull/440)                                                                                  | Caveat [#312](https://github.com/mikepadiernos/plasma-impresario/issues/312)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   |
| M04 Reading and conversation flow ([#6](https://github.com/mikepadiernos/plasma-impresario/issues/6))                  | [PR #451](https://github.com/mikepadiernos/plasma-impresario/pull/451)                                                                                  | Caveats [#442](https://github.com/mikepadiernos/plasma-impresario/issues/442), [#443](https://github.com/mikepadiernos/plasma-impresario/issues/443), [#445](https://github.com/mikepadiernos/plasma-impresario/issues/445), [#449](https://github.com/mikepadiernos/plasma-impresario/issues/449) and [#450](https://github.com/mikepadiernos/plasma-impresario/issues/450). [#444](https://github.com/mikepadiernos/plasma-impresario/issues/444) is ![Merged][merged] ([PR #525](https://github.com/mikepadiernos/plasma-impresario/pull/525)). Live reading, replies and composing are verified with `test_LiveImapCompose` ([live verification](#live-verification-environment)); real-session checks are in [M14](#m14-real-plasma-session-verification)                                                 |
| M05 Search and indexing ([#324](https://github.com/mikepadiernos/plasma-impresario/issues/324))                        | [PR #455](https://github.com/mikepadiernos/plasma-impresario/pull/455)                                                                                  | Caveat [#454](https://github.com/mikepadiernos/plasma-impresario/issues/454)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   |
| M06 Desktop integration and provider support ([#7](https://github.com/mikepadiernos/plasma-impresario/issues/7))       | [PR #489](https://github.com/mikepadiernos/plasma-impresario/pull/489)                                                                                  | Caveats [#457](https://github.com/mikepadiernos/plasma-impresario/issues/457), [#458](https://github.com/mikepadiernos/plasma-impresario/issues/458), [#460](https://github.com/mikepadiernos/plasma-impresario/issues/460)–[#468](https://github.com/mikepadiernos/plasma-impresario/issues/468), [#470](https://github.com/mikepadiernos/plasma-impresario/issues/470)–[#478](https://github.com/mikepadiernos/plasma-impresario/issues/478) and [#488](https://github.com/mikepadiernos/plasma-impresario/issues/488). [#459](https://github.com/mikepadiernos/plasma-impresario/issues/459) is ![Merged][merged] ([PR #526](https://github.com/mikepadiernos/plasma-impresario/pull/526)). The desktop-session check moved to M14 as [#469](https://github.com/mikepadiernos/plasma-impresario/issues/469) |
| M07 Output, notifications and rules automation ([#8](https://github.com/mikepadiernos/plasma-impresario/issues/8))     | [PR #493](https://github.com/mikepadiernos/plasma-impresario/pull/493)                                                                                  | Caveats [#491](https://github.com/mikepadiernos/plasma-impresario/issues/491) and [#492](https://github.com/mikepadiernos/plasma-impresario/issues/492); rules are not yet tried against a live server                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                         |
| M08 Settings and workspace configuration ([#9](https://github.com/mikepadiernos/plasma-impresario/issues/9))           | [PR #500](https://github.com/mikepadiernos/plasma-impresario/pull/500)                                                                                  | Caveats [#496](https://github.com/mikepadiernos/plasma-impresario/issues/496)–[#499](https://github.com/mikepadiernos/plasma-impresario/issues/499)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            |
| M09 Themes and branding foundation ([#10](https://github.com/mikepadiernos/plasma-impresario/issues/10))               | [PR #504](https://github.com/mikepadiernos/plasma-impresario/pull/504)                                                                                  | Caveats [#502](https://github.com/mikepadiernos/plasma-impresario/issues/502) and [#503](https://github.com/mikepadiernos/plasma-impresario/issues/503)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        |
| M10 Reliability, sync and notification quality ([#11](https://github.com/mikepadiernos/plasma-impresario/issues/11))   | [PR #510](https://github.com/mikepadiernos/plasma-impresario/pull/510)                                                                                  | Caveats [#505](https://github.com/mikepadiernos/plasma-impresario/issues/505)–[#509](https://github.com/mikepadiernos/plasma-impresario/issues/509). Work for [#509](https://github.com/mikepadiernos/plasma-impresario/issues/509) merged in [PR #528](https://github.com/mikepadiernos/plasma-impresario/pull/528); the caveat is in ![Development][development] with its other limitations open. The [stabilization gate](quality/stabilization-gate.md) passed                                                                                                                                                                                                                                                                                                                                             |
| M11 Release readiness and polish ([#12](https://github.com/mikepadiernos/plasma-impresario/issues/12))                 | [PR #513](https://github.com/mikepadiernos/plasma-impresario/pull/513)                                                                                  | Caveat [#511](https://github.com/mikepadiernos/plasma-impresario/issues/511). The [release gate](quality/release-gate.md) passed; the Ubuntu renderer sandbox check moved to M14 as [#512](https://github.com/mikepadiernos/plasma-impresario/issues/512) ([the move](#m11-renderer-sandbox-check-moved-to-m14))                                                                                                                                                                                                                                                                                                                                                                                                                                                                                               |
| M12 Nextcloud and digital asset management ([#31](https://github.com/mikepadiernos/plasma-impresario/issues/31))       | [PR #516](https://github.com/mikepadiernos/plasma-impresario/pull/516)                                                                                  | Caveat [#515](https://github.com/mikepadiernos/plasma-impresario/issues/515). On 2026-11-28 the full suite passed (239 tests; `Cryptography_PGP` is excluded for the container's GpgME), the [release gate](quality/release-gate.md) passed all five checks, and `test_LiveNextcloud` passed 13 of 13 against Nextcloud 34.0.6 ([how to run](quality/e2e-coverage.md#how-to-run))                                                                                                                                                                                                                                                                                                                                                                                                                              |

## Pending board actions

Earlier, on 2026-11-29: that day
[#519](https://github.com/mikepadiernos/plasma-impresario/issues/519) moved to
![Review][review] with a Target date of 2026-11-29 when
[PR #545](https://github.com/mikepadiernos/plasma-impresario/pull/545)
opened, was checked in
[#518](https://github.com/mikepadiernos/plasma-impresario/issues/518), and
after it merged moved to ![Completed][completed] and ![Merged][merged] and was
closed as completed. Earlier,
[#520](https://github.com/mikepadiernos/plasma-impresario/issues/520) moved
to ![Development][development] with a Start date of 2026-11-29, then to
![Review][review] with a Target date of 2026-11-29, was checked in
[#518](https://github.com/mikepadiernos/plasma-impresario/issues/518), and
after
[PR #538](https://github.com/mikepadiernos/plasma-impresario/pull/538)
merged moved to ![Completed][completed] and
![Merged][merged] and was closed as completed. Bugs
[#539](https://github.com/mikepadiernos/plasma-impresario/issues/539) to
[#542](https://github.com/mikepadiernos/plasma-impresario/issues/542) were
added in ![Backlog][backlog]. An earlier batch that day:
[#518](https://github.com/mikepadiernos/plasma-impresario/issues/518),
[#519](https://github.com/mikepadiernos/plasma-impresario/issues/519) and
[#509](https://github.com/mikepadiernos/plasma-impresario/issues/509) moved to
![Development][development] with a Start date of 2026-11-28 and a progress
comment, and
[#264](https://github.com/mikepadiernos/plasma-impresario/issues/264) moved to
![Merged][merged] and was closed as completed.

Record new board moves here when they cannot be made at once. Confirm the
current status before acting, and never move a card backward.

## Pending verification

Merged and in-flight milestones whose remaining checks need a live server,
a real Plasma session or another environment, in milestone order.

### M01 release gate and integration

M01 ([#1](https://github.com/mikepadiernos/plasma-impresario/issues/1)) and
all its feature issues, including the renderer port
([#33](https://github.com/mikepadiernos/plasma-impresario/issues/33),
[#65](https://github.com/mikepadiernos/plasma-impresario/issues/65)–[#71](https://github.com/mikepadiernos/plasma-impresario/issues/71))
and the installer
([#57](https://github.com/mikepadiernos/plasma-impresario/issues/57)), are
merged into `main`. M01.04 was completed from automated build, installer,
launch and privacy evidence, without an isolated account or a live Plasma
session.

| Handoff                                                                                               | Moved to                                                                                                                                                      | Board               | State                                                                                                                                  |
| ----------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------- | -------------------------------------------------------------------------------------------------------------------------------------- |
| Live account setup                                                                                    | M02 [#78](https://github.com/mikepadiernos/plasma-impresario/issues/78)                                                                                       | ![Merged][merged]   | ![Done][done] Accepted against disposable Dovecot; see [M02](#m02-shell-and-account-foundation)                                        |
| Live message reading, replies and attachments                                                         | M04 [#93](https://github.com/mikepadiernos/plasma-impresario/issues/93)                                                                                       | ![Merged][merged]   | ![Done][done] Verified against disposable Dovecot with `test_LiveImapCompose`; see [live verification](#live-verification-environment) |
| Plasma desktop-session startup and recovery                                                           | M14 [#469](https://github.com/mikepadiernos/plasma-impresario/issues/469) (from M06.01 [#101](https://github.com/mikepadiernos/plasma-impresario/issues/101)) | ![Defined][defined] | ![Blocked][blocked] Needs a real Plasma session; see [M14](#m14-real-plasma-session-verification)                                      |
| Renderer-enabled and renderer-free installs at protected system prefixes                              | Not assigned                                                                                                                                                  | —                   | ![Planned][planned] Pending                                                                                                            |
| Package lists, package-manager branches and real installs on distribution families other than CachyOS | Not assigned                                                                                                                                                  | —                   | ![Planned][planned] Pending; do not claim support until verified                                                                       |

<details>
<summary>Recorded M01 evidence on CachyOS</summary>

- ![Done][done] **Renderer-free:** on CachyOS x86_64 with Qt 6.12.0, CMake
  4.5.1 and GCC 16.2.1, a renderer-free build and user-prefix install
  succeeded; the installed executable's `--help`, handbook, man page, desktop
  entry and translations were present. A clean renderer-free Debug rebuild
  passed all available CTest cases with `WITH_WEBENGINE=OFF`.
- ![Done][done] **Renderer-enabled:** a Debug build with Qt 6.12.0 and the
  `qt6-webengine` 6.140.0 package passed all 35 CTest cases. Installation to a
  temporary prefix, executable startup and installer checks also passed.
- ![Done][done] **Installer:** package-manager selection follows the
  distribution identity and fails for unsupported or missing managers instead
  of selecting an unrelated one. `install.sh` supports dependency-only checks
  (`--check-deps`, now `--check`), build-only runs (`--build-only`) and explicit renderer
  selection (`--with-webengine`, `--without-webengine`). Its mock suite and
  real temporary-prefix renderer-free and WebEngine installations passed on
  CachyOS.

The [compatibility baseline](philosophy/compatibility.md) records the full
component audit and reproduction steps. Later installer changes (PRs
[#529](https://github.com/mikepadiernos/plasma-impresario/pull/529) and
[#530](https://github.com/mikepadiernos/plasma-impresario/pull/530)) do not
change the open handoffs above.

</details>

### M02 shell and account foundation

M02 ([#4](https://github.com/mikepadiernos/plasma-impresario/issues/4)) is
feature-complete: all 14 roadmap items are checked and
`feature/m02-shell-next` is merged into `main`. Its features were in **M02.01
Headless implementation and verification**
([#318](https://github.com/mikepadiernos/plasma-impresario/issues/318)), built
and verified with offscreen QtTest and the synthetic Dovecot server in
`tools/dev-container/`. The checks that need a real Plasma session, KWallet or
a real provider account moved to
[M14](#m14-real-plasma-session-verification) on 2026-11-25. What remains here
are the [open follow-ups](#open-follow-ups).

#### Issue status

| Issue                                                                 | Feature                                                     | Board             | Notes                                                                                                                                                            |
| --------------------------------------------------------------------- | ----------------------------------------------------------- | ----------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [#4](https://github.com/mikepadiernos/plasma-impresario/issues/4)     | M02 milestone                                               | ![Merged][merged] | Feature-complete                                                                                                                                                 |
| [#318](https://github.com/mikepadiernos/plasma-impresario/issues/318) | M02.01 Headless implementation and verification             | ![Merged][merged] | All 13 features                                                                                                                                                  |
| [#35](https://github.com/mikepadiernos/plasma-impresario/issues/35)   | Mail shell                                                  | ![Merged][merged] | Verified headless; the Plasma-session check is [#315](https://github.com/mikepadiernos/plasma-impresario/issues/315)                                             |
| [#74](https://github.com/mikepadiernos/plasma-impresario/issues/74)   | App skeleton in the design-spec layout                      | ![Merged][merged] | Optional header region                                                                                                                                           |
| [#36](https://github.com/mikepadiernos/plasma-impresario/issues/36)   | Account setup and mailbox state                             | ![Merged][merged] | [Account model decisions](#account-model-decisions)                                                                                                              |
| [#78](https://github.com/mikepadiernos/plasma-impresario/issues/78)   | Account setup, editing, removal, identities and credentials | ![Merged][merged] | Verified against disposable Dovecot; KWallet is [#316](https://github.com/mikepadiernos/plasma-impresario/issues/316)                                            |
| [#80](https://github.com/mikepadiernos/plasma-impresario/issues/80)   | Account grouping, folder navigation and keyboard focus      | ![Merged][merged] | Account sidebar                                                                                                                                                  |
| [#215](https://github.com/mikepadiernos/plasma-impresario/issues/215) | Protocol-aware account and capability model                 | ![Merged][merged] | Unsupported actions hidden                                                                                                                                       |
| [#218](https://github.com/mikepadiernos/plasma-impresario/issues/218) | OAuth account authentication                                | ![Merged][merged] | Headless; live sign-in is [#317](https://github.com/mikepadiernos/plasma-impresario/issues/317), caveat [#362](CAVEATS.md#oauth-sign-in)                         |
| [#75](https://github.com/mikepadiernos/plasma-impresario/issues/75)   | Density modes                                               | ![Merged][merged] | Row-density selector                                                                                                                                             |
| [#76](https://github.com/mikepadiernos/plasma-impresario/issues/76)   | Folder counts and saved searches                            | ![Merged][merged] | Verified against disposable IMAP                                                                                                                                 |
| [#77](https://github.com/mikepadiernos/plasma-impresario/issues/77)   | Milestone gate for later mailbox work                       | ![Merged][merged] | —                                                                                                                                                                |
| [#79](https://github.com/mikepadiernos/plasma-impresario/issues/79)   | Connection, authentication, offline and loading states      | ![Merged][merged] | Footer and per-account status                                                                                                                                    |
| [#81](https://github.com/mikepadiernos/plasma-impresario/issues/81)   | Pane layout, selection and density across sessions          | ![Merged][merged] | Verified against disposable IMAP                                                                                                                                 |
| [#222](https://github.com/mikepadiernos/plasma-impresario/issues/222) | Multiple simultaneous accounts                              | ![Merged][merged] | Verified against disposable IMAP; caveat [#262](CAVEATS.md#multiple-accounts) is resolved in [#420](https://github.com/mikepadiernos/plasma-impresario/pull/420) |

#### Live verification environment

> [!WARNING]
>
> The live tests are opt-in and use only loopback-only Dovecot servers with
> synthetic users and the synthetic password `synthetic-test-only`. Never point
> them at a real account or service.

| Check                         | How to run                                                                                     | Server                                                                                                                                                                                                                                                             | Verifies                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   |
| ----------------------------- | ---------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `test_LiveImap`               | Set `PLASMA_TEST_IMAPS_PORT` to a loopback-only Dovecot IMAPS listener                         | Dovecot 2.4 in the dev container; 2.4.5 at the recorded account-settings run                                                                                                                                                                                       | [#78](https://github.com/mikepadiernos/plasma-impresario/issues/78), [#81](https://github.com/mikepadiernos/plasma-impresario/issues/81), [#76](https://github.com/mikepadiernos/plasma-impresario/issues/76)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                              |
| `test_LiveImapAccounts`       | `tools/dev-container/run.sh sh tools/dev-container/live-imap-accounts.sh` in the dev container | Loopback-only Dovecot 2.4 with synthetic users; 2.4.5 at the recorded run                                                                                                                                                                                          | [#222](https://github.com/mikepadiernos/plasma-impresario/issues/222), [#79](https://github.com/mikepadiernos/plasma-impresario/issues/79), per-account [#76](https://github.com/mikepadiernos/plasma-impresario/issues/76), [#78](https://github.com/mikepadiernos/plasma-impresario/issues/78) removal and credentials, [#42](https://github.com/mikepadiernos/plasma-impresario/issues/42) sleep and wake                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                               |
| `test_LiveImapPanels`         | `tools/dev-container/run.sh sh tools/dev-container/live-imap-panels.sh`                        | Same Dovecot 2.4 helper, seeded with a conversation, attachments and a signed message                                                                                                                                                                              | [#35](https://github.com/mikepadiernos/plasma-impresario/issues/35) embedded panels, screenshots; [#302](https://github.com/mikepadiernos/plasma-impresario/issues/302) related messages on the server and in other folders                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                |
| `test_LiveImapCompose`        | `tools/dev-container/run.sh sh tools/dev-container/live-imap-compose.sh`                       | The same seeded mailbox with a Sent folder; mail goes out through a local sendmail script                                                                                                                                                                          | [#93](https://github.com/mikepadiernos/plasma-impresario/issues/93) reading to responses, [#41](https://github.com/mikepadiernos/plasma-impresario/issues/41) composing and recovery                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       |
| `test_LiveImapOperations`     | `tools/dev-container/run.sh sh tools/dev-container/live-imap-operations.sh`                    | A mailbox with INBOX, Trash, Junk and Projects folders; each step is checked against the Maildir files                                                                                                                                                             | [#5](https://github.com/mikepadiernos/plasma-impresario/issues/5) M03 Move to Trash and Undo, Delete Permanently, Delete and Expunge, Empty Trash and Junk, Rename Folder; [#44](https://github.com/mikepadiernos/plasma-impresario/issues/44) moving mail marked as junk or not junk                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                      |
| `test_LiveImapSearch`         | `tools/dev-container/run.sh sh tools/dev-container/live-imap-search.sh`                        | Two users with nested folders, plus an account whose password is rejected, behind a proxy that stalls or drops the connection, then restarted without ESEARCH; a third user with flags, a keyword, an attachment and a mailing list, also kept offline and indexed | [#331](https://github.com/mikepadiernos/plasma-impresario/issues/331) M05 search across folders and accounts, with places that cannot be searched; [#332](https://github.com/mikepadiernos/plasma-impresario/issues/332) stopping a search and retrying failed places; [#333](https://github.com/mikepadiernos/plasma-impresario/issues/333) explaining searches the server cannot run; [#334](https://github.com/mikepadiernos/plasma-impresario/issues/334) the query syntax; [#335](https://github.com/mikepadiernos/plasma-impresario/issues/335) the search builder; [#336](https://github.com/mikepadiernos/plasma-impresario/issues/336) clearing a search and filters in one step; [#338](https://github.com/mikepadiernos/plasma-impresario/issues/338) saved searches as virtual folders; [#339](https://github.com/mikepadiernos/plasma-impresario/issues/339) a missing chosen folder reported and edited out; [#340](https://github.com/mikepadiernos/plasma-impresario/issues/340) mailing-list views; [#341](https://github.com/mikepadiernos/plasma-impresario/issues/341) the offline search index; [#342](https://github.com/mikepadiernos/plasma-impresario/issues/342) its coverage dialog and pausing |
| `test_LivePop3`               | `tools/dev-container/run.sh sh tools/dev-container/live-pop3.sh`                               | Loopback-only Dovecot 2.4 with POP3 on STLS and TLS ports; 2.4.5 at the recorded run                                                                                                                                                                               | [#216](https://github.com/mikepadiernos/plasma-impresario/issues/216) POP3 downloads over TLS and STLS, a certificate refused until trusted, no second download, removal after download, a wrong password                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                  |
| `test_ClamdScanner liveClamd` | `tools/dev-container/run.sh sh tools/dev-container/live-clamd.sh`                              | ClamAV's `clamd` on a socket in a temporary folder, with only a test signature and a 1 MiB stream limit; 1.4.7 at the recorded run                                                                                                                                 | [#44](https://github.com/mikepadiernos/plasma-impresario/issues/44) a clean file passes, the test signature is reported as a threat, and an oversized stream fails                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                         |
| VNC view                      | `tools/dev-container/vnc.sh`                                                                   | The same seeded mailbox, shown in a VNC session                                                                                                                                                                                                                    | [#35](https://github.com/mikepadiernos/plasma-impresario/issues/35) by hand                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                |

The dev container pins Fedora 44, and `synthetic-dovecot.sh` refuses any
Dovecot outside the 2.4 series, which its configuration requires. It prints
the exact version on each run; record it with new results. The dev container
has no Plasma session, so D-Bus services, KWallet, notifications and the
Plasma look still need a real session.

> [!TIP]
>
> In a container build of a git worktree, also mount the main repository's
> `.git` at its host path, or the version header step fails.

| Variable                                                                                 | Used by                                           | Purpose                                                                                                                                                        |
| ---------------------------------------------------------------------------------------- | ------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `PLASMA_TEST_IMAPS_PORT`                                                                 | All live tests                                    | Loopback IMAPS port. The dev-container scripts set it.                                                                                                         |
| `PLASMA_TEST_IMAP_RESTORE_UID`, `PLASMA_TEST_IMAP_RESTORE_VALIDITY`                      | `test_LiveImap`                                   | Include message restoration. Seed INBOX with a synthetic message with this UID and UIDVALIDITY.                                                                |
| `PLASMA_TEST_IMAP_RESTART_PHASE` (`write`, then `read`), `PLASMA_TEST_IMAP_RESTART_HOME` | `test_LiveImap`                                   | Check restoration across two processes. Requires the restore variables; the home must be a temporary directory named `plasma-impresario-imap-restart-*`.       |
| `PLASMA_TEST_IMAP_SEARCH_SUBJECT`                                                        | `test_LiveImap`                                   | Check folder counts and saved-search filtering. Requires the matching message's UID and UIDVALIDITY; INBOX must contain exactly two unread synthetic messages. |
| `PLASMA_TEST_MAILDIR`                                                                    | `test_LiveImapCompose`, `test_LiveImapOperations` | The synthetic user's Maildir, to check what the server stored. `live-imap-compose.sh` and `live-imap-operations.sh` set it.                                    |
| `PLASMA_TEST_SCREENSHOT_DIR`                                                             | `test_LiveImapPanels`                             | Save layout screenshots. `live-imap-panels.sh` defaults to `<build-dir>/shell-screenshots`.                                                                    |
| `PLASMA_TEST_CLAMD_SOCKET`, `PLASMA_TEST_CLAMD_MARKER`                                   | `test_ClamdScanner`                               | The socket of a running `clamd`, and the text its test signature matches. `live-clamd.sh` sets both; without them the live case is skipped.                    |

#### Verification record

Each M02 feature was verified headless with offscreen QtTest and, where noted,
the live tests above.

<details>
<summary>Verification record for the M02 features</summary>

- ![Done][done] **Account setup,
  [#78](https://github.com/mikepadiernos/plasma-impresario/issues/78):**
  against the disposable Dovecot 2.4.4 container, the app saved IMAP settings,
  recovered from a rejected password, selected INBOX and reconnected after
  going offline.
- ![Done][done] **Account settings, #78:** **Application › Account
  Settings…** opens a dialog for the active account with the Identities, IMAP,
  Offline and SMTP pages, titled with the account name. **Settings…** now holds
  only the application-wide General and Favorite tags pages; saving it no
  longer reconnects the account. Adding an account opens its account settings,
  and so does starting with an unconfigured account.
  `test_AccountSettingsDialog` covers both dialogs, cancelling, and that saving
  edits only the active account. The live setup in `test_LiveImap` passed
  through the new dialog against Dovecot 2.4.5.
  - Fixed during M02: every account opened its offline cache under the same
    SQLite connection name, so each account replaced the previous one's
    connection and an "IMAP Cache Error" appeared at startup with two
    accounts. Each account now uses its own connection name,
    `trojita-imap-cache-<account ID>`.
  - The dialog edits the active account. An account header's menu in the
    folder sidebar opens it for another account by switching first
    ([#262](CAVEATS.md#multiple-accounts)).
- ![Done][done] **Credential defaults and removal, #78:** verified with
  `test_LiveImapAccounts` against Dovecot 2.4.5. Removing a connected
  background account and then the active account deleted each one's settings
  file and stored password, and the remaining account took over with its own
  stored password. A new profile selected QtKeychain, signed in through the
  password prompt when no secret store was available, and wrote no password to
  any settings file. Storage in KWallet still needs a real session
  ([#316](https://github.com/mikepadiernos/plasma-impresario/issues/316)).
- ![Done][done] **Sender identities, #78:** each account has its own
  identities by default, edited on the Identities tab of the Account Settings
  dialog. An account can instead use the identities shared by all accounts; it
  keeps its own list for later. An account can also send with **No identity**:
  the composer then starts with an empty From address, which is typed by hand,
  and adds no signature or organization; the account's own list is kept,
  read-only, for when it switches back. The **Send from** list on the
  Identities tab offers the three choices. On first start, existing accounts
  receive a copy of the previously shared identities, which remain the shared
  list. New accounts start with no identities, and the composer then accepts a
  typed From address. A composer keeps the identities of the account it was
  opened from. `test_AccountIdentities` and `test_MainWindowAccounts` cover the
  defaults, the shared and no-identity options, migration and switching;
  `test_AccountSettingsDialog` chooses **No identity** on the Identities tab
  and checks that only the edited account changes.
- ![Done][done] **Session selection,
  [#81](https://github.com/mikepadiernos/plasma-impresario/issues/81):** the
  app saves a message's account, mailbox, UIDVALIDITY and UID, restores it
  after asynchronous mailbox loading, and cancels pending restoration on
  navigation. Live checks passed restoration, rapid offline/reconnect and
  restoration across application restarts, with and without WebEngine.
  Separate-process tests verify saved selection identifiers, pane proportions
  in wide, compact and one-panel layouts, sidebar position and density across
  close, quit and hidden-window quit.
- ![Done][done] **Saved selection per account, #81 and
  [#222](https://github.com/mikepadiernos/plasma-impresario/issues/222):**
  verified with `test_LiveImapAccounts` against Dovecot 2.4.5. Selecting a
  message in one account and a message and then another folder in a second
  account saved each selection under its own account and left the other
  unchanged. Switching back and forth restored each account's own mailbox and
  message.
- ![Done][done] **Folder counts and saved searches,
  [#76](https://github.com/mikepadiernos/plasma-impresario/issues/76):**
  folders show unread indicators, and tooltips show total, unread and recent
  counts; unknown counts are omitted rather than reported as zero. The search
  options menu saves, runs and deletes named searches for the active account
  and selected folder. Verified with two synthetic messages, with and without
  WebEngine, and per account with three accounts in `test_LiveImapAccounts`.
- ![Done][done] **Multiple accounts, #222 and
  [#79](https://github.com/mikepadiernos/plasma-impresario/issues/79):** each
  account has its own settings file and `ImapAccess`. A toolbar selector, menu
  actions and <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>PgUp</kbd> /
  <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>PgDown</kbd> switch accounts without
  reconnecting. Other accounts connect at startup, and their connection,
  network and authentication status appears in the selector. Cleartext
  passwords are kept per account. Saved searches and folder expansion follow
  the active account; only the migrated legacy account inherits the previously
  shared expansion state.
  - Offscreen tests cover migration, switching, background status, removal,
    keyboard navigation, per-account saved searches and expansion, and pane
    focus cycling.
  - `test_LiveImapAccounts` verified that two background accounts connect at
    startup, that a rejected stored password is flagged in the selector
    without a prompt, and that switching keeps each account's folders, counts
    and saved searches without reconnecting.
  - That check found and fixed two bugs: background accounts never logged in
    because the model connects lazily, and certificate prompts were answered
    for the active account instead of the requesting one.
  - The limitations found then are resolved in
    [#262](CAVEATS.md#multiple-accounts).
  - Changed 2026-11-29 in 44d78c4a: the toolbar account selector is hidden.
    Accounts switch from the folder sidebar, whose Unified Inbox row opens the
    Unified Inbox, and from the menu actions and shortcuts above. The live
    checks above predate this change.
- ![Done][done] **Mail shell,
  [#35](https://github.com/mikepadiernos/plasma-impresario/issues/35):** the
  shell has a left column, main column, right column and footer, with
  connection status in the footer. The Navigation toolbar docks at the left
  window edge by default, and the menu bar is hidden by default. The mailbox
  sidebar can sit in either side column; the message list and reader can be
  side by side, stacked or shown one panel at a time.
  - **View › Embedded Panels** has a submenu per panel: **Show Panel**,
    **Hide When Empty** and a position below the reader, in either side
    column or in the footer. Side columns and the footer appear only while
    they hold the sidebar or a visible panel, and remember their sizes.
  - Attachments is on below the reader by default; Message Details, Contacts
    and Related Messages are off by default in the right column, so the
    default look is unchanged.
  - <kbd>F6</kbd> and <kbd>Shift</kbd>+<kbd>F6</kbd> cycle focus through the
    header (when shown), account selector, folder sidebar, message list,
    reader and each visible embedded panel. Since 44d78c4a (2026-11-29) the
    account selector is hidden, so focus skips it.
  - Offscreen tests cover placement, sidebar swaps, hiding empty regions,
    one-panel layout and size persistence.
  - `test_LiveImapPanels` verified the details, contacts, related messages and
    attachments panels and saves layout screenshots. It found that Contacts
    listed the sender twice when a message has no Reply-To header (fixed). The
    screenshots showed panels squeezed to a sliver when sharing a column,
    attachments below the reader showing one row, and a tall footer; panels
    now start at a size for a few rows and keep a size the user drags them to.
  - Pane sizes saved before the shell carry over to it; the remaining panel
    limitations are
    [caveat #264](CAVEATS.md#related-messages-and-message-details-panels).
  - Moved from #35 to later milestones: server-side related messages
    [#302](https://github.com/mikepadiernos/plasma-impresario/issues/302)
    (M05) and verified security details
    [#303](https://github.com/mikepadiernos/plasma-impresario/issues/303)
    (M04); the My Day / Agenda panel
    [#304](https://github.com/mikepadiernos/plasma-impresario/issues/304) and
    address-book contacts
    [#305](https://github.com/mikepadiernos/plasma-impresario/issues/305)
    (M06.04), all four now Merged; the designed header
    [#306](https://github.com/mikepadiernos/plasma-impresario/issues/306) and
    sliding, floating or rearrangeable panels
    [#307](https://github.com/mikepadiernos/plasma-impresario/issues/307)
    (M13.02), both in the Backlog.
- ![Done][done] **Capability-aware actions,
  [#215](https://github.com/mikepadiernos/plasma-impresario/issues/215):**
  `Gui::CapabilityActionGate` hides the actions the active account's protocol
  cannot perform and shows them again on switching back: folder management as
  `ServerFolders`, junk and tags as `ServerSideFlags`, archive as
  `ServerSideMove`. It re-shows only actions it hid itself. POP3 accounts
  ([#216](https://github.com/mikepadiernos/plasma-impresario/issues/216)) are
  the first to have actions hidden; JMAP (M06.05) and Graph and EWS (M15)
  follow. `test_MainWindowShell` switches between an IMAP and a POP3 account.
- ![Done][done] **Account grouping,
  [#80](https://github.com/mikepadiernos/plasma-impresario/issues/80):** with
  two or more accounts, `Gui::AccountSidebar` shows a header per account above
  the active account's folder tree. Clicking another header switches to it;
  clicking the active one collapses or expands its folders. Up and Down move
  between headers, Return activates, and F6 treats the sidebar as one region.
  With one account no header is shown. The sidebar replaces the bare tree in
  both side columns and the one-panel layout.
- ![Done][done] **Header region,
  [#74](https://github.com/mikepadiernos/plasma-impresario/issues/74):**
  **View › Show Header** adds an optional header above the columns with the
  account, folder and account status. It is off by default and saved as
  `Appearance/ShowHeader` in `plasma-impresariorc`. The designed header stays
  in M13.02 as
  [#306](https://github.com/mikepadiernos/plasma-impresario/issues/306).
- ![Done][done] **OAuth,
  [#218](https://github.com/mikepadiernos/plasma-impresario/issues/218):**
  authorization code flow with PKCE through the browser and a loopback
  redirect, token refresh, and SASL `XOAUTH2`/`OAUTHBEARER` for IMAP and SMTP,
  with Google and Microsoft providers. Grants are stored per account through
  the password plugin and deleted with the account. `test_OAuth` covers
  sign-in, renewal, failures, isolation and the SASL exchanges. Live sign-in is
  [#317](https://github.com/mikepadiernos/plasma-impresario/issues/317) in
  M14; limitations are [caveat #362](CAVEATS.md#oauth-sign-in).

</details>

#### Open follow-ups

- ![Planned][planned] **OAuth:** the M02 items of
  [caveat #362](CAVEATS.md#oauth-sign-in) are merged in
  [#421](https://github.com/mikepadiernos/plasma-impresario/pull/421). Still
  open: the Microsoft tenant and shared token session
  ([#397](https://github.com/mikepadiernos/plasma-impresario/issues/397),
  [#398](https://github.com/mikepadiernos/plasma-impresario/issues/398),
  M15.01), live sign-in
  ([#317](https://github.com/mikepadiernos/plasma-impresario/issues/317),
  M14), and the grant follow-ups
  [#428](https://github.com/mikepadiernos/plasma-impresario/issues/428) and
  [#429](https://github.com/mikepadiernos/plasma-impresario/issues/429) in
  M13.03.
- ![Planned][planned] **Resume:**
  [#362](https://github.com/mikepadiernos/plasma-impresario/issues/362) stays
  open in Review because its remaining items belong to later milestones; move
  it to Completed and close it when they merge.
  Remove each bullet here once its caveat is closed.

#### Account model decisions

These decisions close the account-model questions in
[#36](https://github.com/mikepadiernos/plasma-impresario/issues/36),
[#78](https://github.com/mikepadiernos/plasma-impresario/issues/78),
[#80](https://github.com/mikepadiernos/plasma-impresario/issues/80) and
[#215](https://github.com/mikepadiernos/plasma-impresario/issues/215).

| Area                | Decision                                                                                                                                                                                                                                   | State               |
| ------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------- |
| Account registry    | `Common::AccountRegistry` keeps the account IDs (`account-N`, never reused), display names and the active account in the application settings. The migrated single profile becomes the first account.                                      | ![Decided][decided] |
| Account settings    | Each account has its own settings file for IMAP, offline cache, SMTP and identities. Application settings keep only application-wide options. Each settings file is editable only in its own dialog.                                       | ![Decided][decided] |
| Connection state    | Each account has its own `ImapAccess`, model, offline cache and status. Background accounts connect at startup; switching does not reconnect.                                                                                              | ![Decided][decided] |
| Protocol            | The account's own settings store its protocol under `account.protocol` (`imap`, `pop3` or `jmap`). Accounts without it are IMAP; an unknown value is reported and treated as IMAP. `AccountCapabilities::forAccount` reads it.             | ![Decided][decided] |
| Identities          | Each account has its own identities by default. It can instead use the shared identities, or no identity, in which case the composer starts with an empty From address and no signature. The account's own identities are kept either way. | ![Decided][decided] |
| Credentials         | Passwords are stored per account ID and per service (`imap`, `smtp`). New profiles use QtKeychain; profiles with legacy cleartext passwords keep the cleartext store.                                                                      | ![Decided][decided] |
| Removal             | Removal deletes the account's settings file, registry entry, stored passwords and offline cache.                                                                                                                                           | ![Decided][decided] |
| Folder structure    | Each account has its own folder tree. With several accounts, the sidebar is an accordion: a header per account and the active account's tree under its header ([#80](https://github.com/mikepadiernos/plasma-impresario/issues/80)).       | ![Decided][decided] |
| Unavailable actions | Actions an account's protocol does not support are hidden, not disabled, through `CapabilityActionGate` ([#215](https://github.com/mikepadiernos/plasma-impresario/issues/215)). New server-dependent actions must be registered with it.  | ![Decided][decided] |
| Mailbox lifecycle   | Accounts are created at startup and kept across switches; folders load on demand, and the selected mailbox and message are restored per account. Removal also deletes OAuth grants.                                                        | ![Decided][decided] |

### M14 real Plasma session verification

These checks need a real KDE Plasma session, KWallet or a real provider
account, which the headless dev container cannot provide. They were the M02.02
subsection until 2026-11-25 and became their own milestone so that M02 can be
completed and merged; the M06.01 desktop-session check joined them on
2026-11-27, the M11 renderer sandbox check on 2026-11-28 and two M13.09 checks
on 2026-12-02.
[#319](https://github.com/mikepadiernos/plasma-impresario/issues/319), the
former M02.02 subsection, is the M14 parent issue. M14 depends on M02, which
is merged, and does not block later milestones.

| Issue                                                                 | Feature                                                                                                                                  | Board               | State                                                                |
| --------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------- | ------------------- | -------------------------------------------------------------------- |
| [#319](https://github.com/mikepadiernos/plasma-impresario/issues/319) | M14 milestone                                                                                                                            | ![Defined][defined] | ![Blocked][blocked] Needs a real Plasma session                      |
| [#315](https://github.com/mikepadiernos/plasma-impresario/issues/315) | Mail shell and embedded panels in Plasma (from [#35](https://github.com/mikepadiernos/plasma-impresario/issues/35))                      | ![Defined][defined] | ![Blocked][blocked] Needs a real Plasma session                      |
| [#316](https://github.com/mikepadiernos/plasma-impresario/issues/316) | KWallet credential storage in Plasma (from [#78](https://github.com/mikepadiernos/plasma-impresario/issues/78))                          | ![Defined][defined] | ![Blocked][blocked] Needs a real Plasma session and KWallet          |
| [#317](https://github.com/mikepadiernos/plasma-impresario/issues/317) | OAuth sign-in with a real provider account (from [#218](https://github.com/mikepadiernos/plasma-impresario/issues/218))                  | ![Defined][defined] | ![Blocked][blocked] Needs a Plasma session and a provider account    |
| [#469](https://github.com/mikepadiernos/plasma-impresario/issues/469) | Desktop-session startup, recovery and integration in Plasma (from [#101](https://github.com/mikepadiernos/plasma-impresario/issues/101)) | ![Defined][defined] | ![Blocked][blocked] Needs a real Plasma session                      |
| [#512](https://github.com/mikepadiernos/plasma-impresario/issues/512) | Renderer sandbox on Ubuntu 24.04 and later (from [#381](https://github.com/mikepadiernos/plasma-impresario/issues/381))                  | ![Defined][defined] | ![Blocked][blocked] Needs Ubuntu with KDE Frameworks 6.26.0 or newer |
| [#198](https://github.com/mikepadiernos/plasma-impresario/issues/198) | Plasma theme, icons, notifications, file dialogs and session behavior (moved from M13.09)                                                | ![Defined][defined] | ![Blocked][blocked] Needs a real Plasma session                      |
| [#202](https://github.com/mikepadiernos/plasma-impresario/issues/202) | Mail integration with KDE Plasma services, KIO, file handling and session integration (moved from M13.09)                                | ![Defined][defined] | ![Blocked][blocked] Needs a real Plasma session                      |

#### How to resume

1. Install a current build in a Plasma 6 session on the
   [compatibility baseline](philosophy/compatibility.md), using a synthetic or
   disposable account.
2. Complete
   [#315](https://github.com/mikepadiernos/plasma-impresario/issues/315),
   [#316](https://github.com/mikepadiernos/plasma-impresario/issues/316), [#198](https://github.com/mikepadiernos/plasma-impresario/issues/198), [#202](https://github.com/mikepadiernos/plasma-impresario/issues/202) and
   [#469](https://github.com/mikepadiernos/plasma-impresario/issues/469) by
   following the acceptance criteria in each issue, and record the Plasma, Qt
   and KDE Frameworks versions.
3. Complete
   [#317](https://github.com/mikepadiernos/plasma-impresario/issues/317) with
   a provider account you control;
   [#218](https://github.com/mikepadiernos/plasma-impresario/issues/218) is
   implemented.
4. Complete [#512](https://github.com/mikepadiernos/plasma-impresario/issues/512)
   on Ubuntu 24.04 or later with
   `kernel.apparmor_restrict_unprivileged_userns=1`, following its acceptance
   criteria; the installer step from
   [#381](https://github.com/mikepadiernos/plasma-impresario/issues/381) is
   implemented.
5. Advance each issue through the board workflow, then close
   [#319](https://github.com/mikepadiernos/plasma-impresario/issues/319).

## Refactor work

The [refactor plan](reviews/refactor-plan.md) and its
[issue index](reviews/refactor-issue-drafts.md) describe the phases; this
section keeps only what blocks them.

### Refactor test failures and pitfalls

> [!WARNING]
>
> Expect three offscreen failures until bugs
> [#539](https://github.com/mikepadiernos/plasma-impresario/issues/539) to
> [#541](https://github.com/mikepadiernos/plasma-impresario/issues/541) are
> fixed; details are in [bugs](BUGS.md#open-issues). The intermittent
> `test_SearchIndex` failure under parallel runs,
> [#559](https://github.com/mikepadiernos/plasma-impresario/issues/559), is fixed. The intermittent live
> check,
> [#542](https://github.com/mikepadiernos/plasma-impresario/issues/542), was
> fixed in [PR #544](https://github.com/mikepadiernos/plasma-impresario/pull/544).

- ![Done][done] **Filed, 2026-11-29:** the failures seen on `main` and on the
  Phase 2 branch became `[bug]` issues #539 to #542, on the board in
  ![Backlog][backlog].
- ![Planned][planned] **Build and test pitfalls** in the dev container:
  - Build with `-j3` or less; more parallel jobs ran out of memory and
    killed `cc1plus`.
  - Remove stale `build-container/keys/S.gpg-agent*` sockets before
    `ctest`; a socket left by an earlier run can make the PGP tests fail.
  - A git worktree's `.git` file points at the main checkout, so also mount
    the main checkout's `.git` directory read-only at its own absolute path,
    or the version step cannot run `git`.
- ![Done][done] **Filed and fixed, 2026-11-30:** the parallel-load failure
  of `test_SearchIndex` became #559 and was fixed on
  `fix/559-searchindex-progress`.
- ![Planned][planned] **How to resume:** remove the warning once #539 to #541
  are fixed. Keep the pitfalls while they still apply, or move them to
  [building outside Plasma](../CONTRIBUTING.md#building-outside-plasma).

### Refactor Phase 6 real-session remainder

- ![Blocked][blocked] **Blocker:** the offscreen part of Phase 6
  ([#524](https://github.com/mikepadiernos/plasma-impresario/issues/524)) is done,
  but its three scenario groups need a real KDE Plasma session, which the dev
  container cannot provide. The work overlaps
  [M14](#m14-real-plasma-session-verification).
- **Confirmed state, 2026-11-29:** #524 is in ![Development][development]
  with a Start date of 2026-11-29; the tracking issue
  [#518](https://github.com/mikepadiernos/plasma-impresario/issues/518) stays
  in Development.
- **Still to verify in Plasma:**
  1. Desktop integration: notifications, activation, the tray and task
     manager, a hidden start from the autostart entry after login and the
     portal chooser.
  2. File workflows: attachment handoff and remote fetch with a real file
     manager.
  3. Accessibility: <kbd>F6</kbd> and Find with Orca, high-contrast colour
     schemes and fractional scaling.
- **How to resume:**
  1. Install a build in Plasma as in step 1 of
     [M14 real Plasma session verification](#m14-real-plasma-session-verification).
  2. Work through the three groups, updating each matching
     [edge case](EDGE.md) to Verified with the Plasma, Qt and KDE Frameworks
     versions.
  3. Move #524 to Review, then Completed and Merged when its pull request
     merges; set the Target date of #518 and close it once #524 is complete.

### Refactor issue creation and board setup

- ![Done][done] **Completed, 2026-11-28:** creating refactor issues through
  the GitHub MCP write API was blocked for the Enterprise Managed User
  account. The issues were then created with authenticated `gh` commands using
  the maintainer account: parent
  [#518](https://github.com/mikepadiernos/plasma-impresario/issues/518) with
  sub-issues
  [#519](https://github.com/mikepadiernos/plasma-impresario/issues/519)–[#524](https://github.com/mikepadiernos/plasma-impresario/issues/524),
  all on the project board in Defined.
- ![Done][done] **Retitled, 2026-11-29:**
  [#518](https://github.com/mikepadiernos/plasma-impresario/issues/518) and
  [#524](https://github.com/mikepadiernos/plasma-impresario/issues/524) now
  refer to M14 for real-session verification.
- ![Done][done] **Moved, 2026-11-29:** Phase 1
  ([#519](https://github.com/mikepadiernos/plasma-impresario/issues/519)) and the
  tracking issue moved to Development with a Start date of 2026-11-28.
- ![Done][done] **Merged, 2026-11-29:** Phase 1
  ([#519](https://github.com/mikepadiernos/plasma-impresario/issues/519))
  moved to Review when
  [PR #545](https://github.com/mikepadiernos/plasma-impresario/pull/545)
  opened, and to Completed and Merged when it merged; it is closed as
  completed.
- ![Done][done] **Merged, 2026-11-29:** Phase 2
  ([#520](https://github.com/mikepadiernos/plasma-impresario/issues/520))
  moved to Development when its work began, to Review when
  [PR #538](https://github.com/mikepadiernos/plasma-impresario/pull/538)
  opened, and to Completed and Merged when it
  merged; it is closed as completed.
- ![Done][done] **Moved, 2026-11-29:** Phase 6
  ([#524](https://github.com/mikepadiernos/plasma-impresario/issues/524))
  moved to Development with a Start date of 2026-11-29.

## Board and issue handoffs

Handoffs on board, issue and milestone structure that still need the
maintainer.

### M15 Microsoft milestone

> [!CAUTION]
>
> ![Blocked][blocked] **Microsoft app registration,
> [#396](https://github.com/mikepadiernos/plasma-impresario/issues/396):**
> needs the maintainer's Microsoft account, so it cannot be done here. M15
> ([#388](https://github.com/mikepadiernos/plasma-impresario/issues/388)) and
> its items stay in the Backlog until it is done. The plan is in
> [App registration](integrations/microsoft.md#app-registration).

To resume:

1. Use a work or school Microsoft Entra tenant with a DNS-verified project
   domain; an app registered with a personal Microsoft account cannot be
   publisher-verified later.
2. Register "Plasma Impresario" for accounts in any organizational directory
   and personal Microsoft accounts, as a mobile and desktop client with the
   `http://localhost` redirect and public client flows allowed, and add the
   delegated permissions listed in the guide.
3. Record the client ID for release builds through
   `IMPRESARIO_OAUTH_MICROSOFT_CLIENT_ID`; it is not a secret.
4. Ask the KDE PIM developers, such as Daniel Vrátil, in the KDE PIM Matrix
   room whether KMail's and the EWS resource's client IDs are
   publisher-verified and which tenant holds them.
5. Ask KDE e.V. whether it can host or publisher-verify the app, and record
   both answers in #396.
6. Remove this section when #396 is done.

<details>
<summary>Milestone history, 2026-11-25 to 2026-11-28</summary>

These entries keep the milestone numbers in use when they were written.

- ![Done][done] **Inserted, 2026-11-25**
  ([#385](https://github.com/mikepadiernos/plasma-impresario/issues/385)):
  Microsoft accounts and Exchange became M13
  ([#388](https://github.com/mikepadiernos/plasma-impresario/issues/388))
  before Refinements, which became M14; Real Plasma session verification
  became M15. The GitHub milestone "M13: Microsoft accounts and Exchange",
  subsections
  [#389](https://github.com/mikepadiernos/plasma-impresario/issues/389)–[#395](https://github.com/mikepadiernos/plasma-impresario/issues/395)
  and features
  [#396](https://github.com/mikepadiernos/plasma-impresario/issues/396)–[#417](https://github.com/mikepadiernos/plasma-impresario/issues/417)
  were created in the Backlog, and #388 is blocked by M02
  ([#4](https://github.com/mikepadiernos/plasma-impresario/issues/4)).
- ![Done][done] **Moved:**
  [#219](https://github.com/mikepadiernos/plasma-impresario/issues/219) and
  [#220](https://github.com/mikepadiernos/plasma-impresario/issues/220) moved
  from M06.05
  ([#43](https://github.com/mikepadiernos/plasma-impresario/issues/43)) to
  M13.02 ([#390](https://github.com/mikepadiernos/plasma-impresario/issues/390))
  and M13.03
  ([#391](https://github.com/mikepadiernos/plasma-impresario/issues/391)) with
  their milestone and were retitled "M13:". #43 and
  [#7](https://github.com/mikepadiernos/plasma-impresario/issues/7) no longer
  list them.
- ![Done][done] **Renumbered:** GitHub milestone "M13: Real Plasma session
  verification" is now "M15: …", and
  [#319](https://github.com/mikepadiernos/plasma-impresario/issues/319) and
  [#315](https://github.com/mikepadiernos/plasma-impresario/issues/315)–[#317](https://github.com/mikepadiernos/plasma-impresario/issues/317)
  were retitled "M15:". Roadmap-number references in the bodies of #4,
  [#324](https://github.com/mikepadiernos/plasma-impresario/issues/324),
  [#329](https://github.com/mikepadiernos/plasma-impresario/issues/329),
  [#349](https://github.com/mikepadiernos/plasma-impresario/issues/349),
  [#362](https://github.com/mikepadiernos/plasma-impresario/issues/362),
  [#382](https://github.com/mikepadiernos/plasma-impresario/issues/382) and
  [#383](https://github.com/mikepadiernos/plasma-impresario/issues/383) were
  shifted, and the #362 recommendation comment links M13.01
  ([#397](https://github.com/mikepadiernos/plasma-impresario/issues/397),
  [#398](https://github.com/mikepadiernos/plasma-impresario/issues/398)).
- ![Done][done] **E-Mail checklists:** recommendations
  [#369](https://github.com/mikepadiernos/plasma-impresario/issues/369)–[#375](https://github.com/mikepadiernos/plasma-impresario/issues/375)
  and
  [#377](https://github.com/mikepadiernos/plasma-impresario/issues/377)–#383
  were added to their parent issues' feature lists.
- ![Done][done] **Merged:** #385 merged in
  [#418](https://github.com/mikepadiernos/plasma-impresario/pull/418) and is
  closed and Merged on the board.
- ![Done][done] **Moved last, 2026-11-28:** Microsoft accounts and Exchange
  became M15, after Refinements (now M13) and Real Plasma session
  verification (now M14). The three GitHub milestones were renamed, issue
  titles and `Milestone:` lines were retitled, and milestone references in
  issue bodies and the docs were shifted: 136 titles, 139 issue bodies and the
  26 caveat recommendation comments that mention these milestones. #512 joined
  the M14 milestone. Historical #322 and #385, and dated progress comments,
  were left as written.

</details>

### Milestone feature-issue synchronization

- ![In progress][in-progress] **Ongoing:** keep roadmap links, issue parents,
  milestone assignments and project status synchronized when roadmap scope
  changes.
- ![Done][done] **M01–M15:** each roadmap item has its own linked project card
  and issue. Items belong to their subsection issue where applicable, or
  otherwise to their milestone issue; subsection issues belong to the
  milestone issue. Issue milestone assignments and parent links were verified.
  Existing project statuses were preserved when the cards were created.

<details>
<summary>Synchronization history, 2026-11-24 and 2026-11-25</summary>

- ![Done][done] **Renumbered, 2026-11-25:** 167 issue titles and 115
  issue-body `Milestone:` lines now use roadmap milestone numbers, keeping
  their subsection suffixes. Six GitHub milestones were renamed to match the
  roadmap (M06, M07, M10, M11, M12 and M13), and eight closed, empty
  milestones were renamed "Retired: …" instead of being deleted. This replaces
  the closed reorder
  [#249](https://github.com/mikepadiernos/plasma-impresario/issues/249) and its
  pull request
  [#250](https://github.com/mikepadiernos/plasma-impresario/pull/250).
- ![Done][done] **Board audit, 2026-11-24:** every roadmap checkbox matches
  its issue's board status, every closed issue is Completed or Merged, and
  sub-issue milestones match their parents. Missing Start and Target dates
  were filled in from issue, pull request and commit dates for the M01
  features, bugs
  [#228](https://github.com/mikepadiernos/plasma-impresario/issues/228) and
  [#241](https://github.com/mikepadiernos/plasma-impresario/issues/241),
  documentation issues
  [#239](https://github.com/mikepadiernos/plasma-impresario/issues/239), #249,
  [#251](https://github.com/mikepadiernos/plasma-impresario/issues/251),
  [#255](https://github.com/mikepadiernos/plasma-impresario/issues/255) and
  [#258](https://github.com/mikepadiernos/plasma-impresario/issues/258), and
  [#36](https://github.com/mikepadiernos/plasma-impresario/issues/36).
  [#49](https://github.com/mikepadiernos/plasma-impresario/issues/49) now
  lists only its own M09.01 feature and links
  [#123](https://github.com/mikepadiernos/plasma-impresario/issues/123) and
  [#124](https://github.com/mikepadiernos/plasma-impresario/issues/124).
- ![Done][done] **Parent checklists, 2026-11-24:** linked feature checkboxes
  in issue bodies match their issues' board statuses, and
  [#4](https://github.com/mikepadiernos/plasma-impresario/issues/4) now lists
  [#74](https://github.com/mikepadiernos/plasma-impresario/issues/74),
  [#78](https://github.com/mikepadiernos/plasma-impresario/issues/78),
  [#79](https://github.com/mikepadiernos/plasma-impresario/issues/79) and
  [#80](https://github.com/mikepadiernos/plasma-impresario/issues/80). The
  Merged M01 issues
  [#33](https://github.com/mikepadiernos/plasma-impresario/issues/33),
  [#34](https://github.com/mikepadiernos/plasma-impresario/issues/34) and
  [#57](https://github.com/mikepadiernos/plasma-impresario/issues/57) check
  the tasks backed by merged work and recorded evidence. Each one leaves its
  live-reading, system-prefix or other-distribution tasks unchecked, with a
  note pointing to the [M01 handoff](#m01-release-gate-and-integration).
- ![Done][done] **Wording,
  [#87](https://github.com/mikepadiernos/plasma-impresario/issues/87):** the
  M03 roadmap item now matches its issue title, "Provide an Aqua
  Mail-inspired message list", and links the
  [message list design](philosophy/designs.md#message-list-presentation).

</details>

## Resolved handoffs

Short dated records of handoffs that are finished. They stay here so that
links to them keep working; remove an entry when nothing links to it.

### Refactor local build validation blocker

- ![Done][done] **Resolved, 2026-11-29:** refactor changes could not be
  built on the maintainer's macOS host, because the `mise` `ninja` shim had
  no version and ECM 6.26.0 was missing, and Phase 1 merged in
  [PR #527](https://github.com/mikepadiernos/plasma-impresario/pull/527)
  without a local build. Builds and tests now run in the dev container
  ([building outside Plasma](../CONTRIBUTING.md#building-outside-plasma)) in
  a separate `build-container` directory, so the host and container no
  longer overwrite each other's cache in `build/`. The Phase 2 branch, which
  contains the Phase 1 code, built and passed there; the result is on
  [#519](https://github.com/mikepadiernos/plasma-impresario/issues/519).
  Container pitfalls are in
  [refactor test failures and pitfalls](#refactor-test-failures-and-pitfalls).

### M06.01 desktop-session check moved to M14

- ![Done][done] **Moved, 2026-11-27:** the M06.01 roadmap item "Verify live
  desktop-session startup, recovery, and integration behavior", which shared
  [#101](https://github.com/mikepadiernos/plasma-impresario/issues/101)'s
  board card, needs a real Plasma session. It became
  [#469](https://github.com/mikepadiernos/plasma-impresario/issues/469) in
  M14, a sub-issue of
  [#319](https://github.com/mikepadiernos/plasma-impresario/issues/319) in
  Defined, and the roadmap item moved to M14. M06 now has 26 roadmap items and
  M14 has 4; #101 links to #469.

### M13.09 items moved to M14

- ![Done][done] **Moved, 2026-12-02:** the M13.09 roadmap items "Verify Plasma
  theme, icons, notifications, file dialogs, and session behavior" (#198) and
  "Review mail integration with KDE Plasma services" (#202) need a real Plasma
  session. Both became sub-issues of
  [#319](https://github.com/mikepadiernos/plasma-impresario/issues/319) in M14, which now has 7 roadmap items. #28 keeps #197, #199 and
  #200 and has no target date until they are complete.

### M06 item cards

Three M06 roadmap items had no sub-issue; their board cards were the feature
issues themselves, and each item was checked when its card moved to
Completed. All of these issues are now Merged.

- ![Done][done] **Completed, 2026-11-27:** "Add ClamAV and spam-handling hooks
  for safer mail processing and filtering" (M06.06) is
  [#44](https://github.com/mikepadiernos/plasma-impresario/issues/44), which
  moved to Completed and was closed; the item is checked.
- ![Done][done] **Completed, 2026-11-27:** "Connect the app to KDE and Plasma
  system services, notifications, and account lifecycle behavior" (M06.01) is
  [#42](https://github.com/mikepadiernos/plasma-impresario/issues/42), which
  moved to Completed and was closed when the Plasma widgets
  ([#245](https://github.com/mikepadiernos/plasma-impresario/issues/245))
  entered Review; the item is checked.
- ![Done][done] **Completed, 2026-11-27:** "Add provider support for Gmail,
  Outlook, and other major mail services alongside IMAP" (M06.05) is
  [#43](https://github.com/mikepadiernos/plasma-impresario/issues/43), which
  moved to Completed and was closed once Gmail, POP3
  ([#216](https://github.com/mikepadiernos/plasma-impresario/issues/216)) and
  JMAP ([#217](https://github.com/mikepadiernos/plasma-impresario/issues/217))
  were done; the item is checked.
- ![Done][done] **Completed, 2026-11-27:** JMAP (M06.05) is
  [#217](https://github.com/mikepadiernos/plasma-impresario/issues/217), which
  moved to Completed and was closed; its limitations are caveat
  [#488](https://github.com/mikepadiernos/plasma-impresario/issues/488). POP3
  ([#216](https://github.com/mikepadiernos/plasma-impresario/issues/216)) also
  moved to Completed. All 26 M06 items are checked, and M06 later merged in
  [PR #489](https://github.com/mikepadiernos/plasma-impresario/pull/489).

### M11 renderer sandbox check moved to M14

- ![Done][done] **Moved, 2026-11-28:** the M11 item for
  [#381](https://github.com/mikepadiernos/plasma-impresario/issues/381) asked
  both to verify the QtWebEngine renderer sandbox on Ubuntu 24.04 and later
  and to install an AppArmor profile when needed. The installer step is
  implemented and covered by mock tests in `tests/test_install.sh`. The check
  on Ubuntu cannot run here: the dev container is Fedora without AppArmor, and
  Ubuntu 24.04 ships KDE Frameworks older than the 6.26.0 minimum. It became
  [#512](https://github.com/mikepadiernos/plasma-impresario/issues/512) in
  M14, a sub-issue of
  [#319](https://github.com/mikepadiernos/plasma-impresario/issues/319) in
  Defined; the M11 item and #381 were reworded to the installer step. M14 now
  has 5 roadmap items. The open check is tracked in
  [M14](#m14-real-plasma-session-verification).

### Roadmap issue links

- ![Done][done] **Converted, 2026-11-27:** every roadmap checklist item and
  `**Project:**` line in [the roadmap](ROADMAP.md) links to its issue as
  `[#N]` instead of a project-board card. `tools/roadmap-issue-links.py`
  converts board item links and `--check` reports any that remain.
- ![Done][done] **Split issues, 2026-11-27:** five roadmap items that shared
  another item's issue now have their own. Two were closed and Merged, with
  the evidence recorded in their source issues:
  - [#479](https://github.com/mikepadiernos/plasma-impresario/issues/479)
    split from
    [#78](https://github.com/mikepadiernos/plasma-impresario/issues/78)
  - [#480](https://github.com/mikepadiernos/plasma-impresario/issues/480)
    split from
    [#93](https://github.com/mikepadiernos/plasma-impresario/issues/93)

  Three were in the Backlog at the time:
  - [#481](https://github.com/mikepadiernos/plasma-impresario/issues/481)
    split from
    [#127](https://github.com/mikepadiernos/plasma-impresario/issues/127)
    (Merged since)
  - [#482](https://github.com/mikepadiernos/plasma-impresario/issues/482)
    split from
    [#54](https://github.com/mikepadiernos/plasma-impresario/issues/54)
    (Merged since)
  - [#483](https://github.com/mikepadiernos/plasma-impresario/issues/483)
    split from
    [#148](https://github.com/mikepadiernos/plasma-impresario/issues/148)
    (still in the Backlog)

  Each is a sub-issue of its siblings' parent and is listed in that parent's
  checklist where it has one. The Plasma-session smoke item that shared
  [#101](https://github.com/mikepadiernos/plasma-impresario/issues/101) links
  to [#469](https://github.com/mikepadiernos/plasma-impresario/issues/469) in
  M14.

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[blocked]: https://img.shields.io/badge/Blocked-cf222e
[completed]: https://img.shields.io/badge/Completed-2da44e
[decided]: https://img.shields.io/badge/Decided-1a7f37
[defined]: https://img.shields.io/badge/Defined-57606a
[development]: https://img.shields.io/badge/Development-9a6700
[done]: https://img.shields.io/badge/Done-1a7f37
[in-progress]: https://img.shields.io/badge/In_progress-9a6700
[merged]: https://img.shields.io/badge/Merged-8250df
[planned]: https://img.shields.io/badge/Planned-6e7781
[review]: https://img.shields.io/badge/Review-2f81f7
