# Plasma Impresario documentation

**[Documentation hub](README.md)** · **[Application](../README.md)** ·
**[Roadmap](ROADMAP.md)** · **[Pending tasks](TODO.md)** ·
**[Bugs](BUGS.md)** · **[Caveats](CAVEATS.md)** · **[Edge cases](EDGE.md)** ·
**[Contributing](../CONTRIBUTING.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

This hub is the index of every current document, as of 2026-11-30. Each topic
has one source of truth; other documents link to it instead of repeating it.
The uppercase files at the top of `docs/` track the work; every other page
lives in a lowercase subfolder by topic, such as `quality/` for the gates,
audits and analyzer reports, and `reference/` for the settings reference.

**Legend:** ![Backlog][backlog] or ![Defined][defined] board status of the
work a document plans · ![Limitation][limitation] limits of shipped features
· ![Needs verification][needs-verification] scenarios still to check ·
![Planned][planned] targets, not current behavior ·
![Recommended][recommended] guidance and influences

## Contents

- [Start here](#start-here)
- [Plan and track](#plan-and-track)
- [Quality and release](#quality-and-release)
- [Reviews and refactoring](#reviews-and-refactoring)
- [Design and product](#design-and-product)
- [Integrations](#integrations)
- [Specifications and references](#specifications-and-references)
- [Screenshots](#screenshots)
- [Historical archive](#historical-archive)

## Start here

| Guide                                         | What it covers                                                                         |
| --------------------------------------------- | -------------------------------------------------------------------------------------- |
| [Project README](../README.md)                | Highlights, screenshots, installing, building and product direction                    |
| [Features](FEATURES.md)                       | What works today by area, with milestones, verification, limits and the command line   |
| [Project status](../README.md#project-status) | Progress and board status of every milestone                                           |
| [Installation](INSTALL.md)                    | Supported platforms, installer options, updates, data locations and troubleshooting    |
| [Settings reference](reference/settings.md)   | Every setting's default, key, scope, storage, apply mode and restart or reconnect need |
| [Security policy](../SECURITY.md)             | Supported versions, private vulnerability reports and security posture                 |
| [Contributing](../CONTRIBUTING.md)            | Development workflow, documentation style and the headless container                   |
| [Project instructions](../CLAUDE.md)          | Conventions for code, roadmap, board and branches                                      |

## Plan and track

| Document                                                        | Source of truth for                                       |
| --------------------------------------------------------------- | --------------------------------------------------------- |
| [Roadmap](ROADMAP.md)                                           | Milestones, scope, architecture and delivery order        |
| [Pending tasks](TODO.md)                                        | Blockers, verification records and resumable handoffs     |
| [Reported bugs](BUGS.md)                                        | User-visible bugs and their resolution status             |
| ![Limitation][limitation] [Caveats and security](CAVEATS.md)    | Current limitations, security posture and recommendations |
| ![Needs verification][needs-verification] [Edge cases](EDGE.md) | Boundary scenarios and the tests that cover them          |

The documents feed each other as work moves through the
[project board](https://github.com/users/mikepadiernos/projects/4):

```mermaid
flowchart TD
    A[Roadmap: milestones and features] --> B[Project board: issue status]
    B --> C[Pending tasks: blockers and handoffs]
    B --> D[Bugs: confirmed defects]
    B --> E[Caveats: limits of completed features]
    E --> F[Edge cases: scenarios to test]
    C --> B
```

> [!IMPORTANT]
>
> The roadmap defines intended scope. Pending tasks are handoffs, caveats
> describe limitations, edge cases are test candidates and bugs are confirmed
> defects. None of them is a completion marker: an item is done only when its
> issue is ![Completed][completed] or ![Merged][merged] on the
> [project board](https://github.com/users/mikepadiernos/projects/4).

## Quality and release

| Document                                                    | Source of truth for                                                                                      |
| ----------------------------------------------------------- | -------------------------------------------------------------------------------------------------------- |
| [Stabilization gate](quality/stabilization-gate.md)         | The M10 gate's criteria, script and latest result                                                        |
| [Performance and resource use](quality/performance.md)      | Workload measurements, budgets and how to repeat them                                                    |
| [Sanitizer runs](quality/sanitizers.md)                     | Sanitizer builds, findings and suppressions                                                              |
| [Security review](quality/security-review.md)               | Static analysis, binary hardening, dependency and secret checks, and the residual risks                  |
| [Static analysis](quality/static-analysis.md)               | Core Guidelines, clazy and GCC analyzer findings classified against KDE and Qt conventions               |
| [Accessibility audit](quality/accessibility.md)             | The M11 accessible-name, keyboard, scaling and localization checks                                       |
| [Environments and configurations](quality/environments.md)  | Accessibility, translations, scaling, optional builds and distributions checked, and what was not tested |
| [End-to-end coverage](quality/e2e-coverage.md)              | The M11 map of user workflows to the live and offscreen tests                                            |
| [Integration validation](quality/integration-validation.md) | The M13 check of providers, Nextcloud, desktop handoffs and Plasma Opus together                         |
| [Mail operation outcomes](quality/operations-coverage.md)   | The M13 tests of each mail operation's failures and recovery                                             |
| [Workflow inventory](quality/workflow-inventory.md)         | The M13 list of every entry point and the check that covers it                                           |
| [Workflow friction](quality/workflow-friction.md)           | The M13 review of frequent tasks, their entry points and recovery, and the friction left                 |
| [Inspiration gaps](quality/inspiration-gaps.md)             | The M13 comparison of supported workflows with the inspiration principles, and the ranked gaps           |
| [Acceptance map](refinements/acceptance.md)                 | The M13 tests, live checks and latest result of each refinement area                                     |
| [Release gate](quality/release-gate.md)                     | The M11 release checks, how to run them and the latest result                                            |
| [Release readiness](RELEASE.md)                             | Release criteria, the release decision, known issues and caveat triage                                   |

## Reviews and refactoring

| Document                                                                        | What it covers                                                                                                                                                                                                                                                                              |
| ------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [Milestone review (M01–M12)](reviews/m01-m12-review.md)                         | Dated delivery review of M01–M12 and prioritized recommendations                                                                                                                                                                                                                            |
| [Refactor plan](reviews/refactor-plan.md)                                       | Phased plan for complexity reduction and edge-case hardening                                                                                                                                                                                                                                |
| ![Development][development] [Refactor issues](reviews/refactor-issue-drafts.md) | Refactor issues: the tracking issue ([#518](https://github.com/mikepadiernos/plasma-impresario/issues/518)) and its phases ([#519](https://github.com/mikepadiernos/plasma-impresario/issues/519)–[#524](https://github.com/mikepadiernos/plasma-impresario/issues/524)), with board status |

> [!NOTE]
>
> The reviews predate the renumbering of 2026-11-28 and keep the old
> milestone numbers: their "M15" is today's
> [M14](ROADMAP.md#m14-real-plasma-session-verification) (real Plasma session
> checks), and their "M13 expansion" for OAuth is today's
> [M15](ROADMAP.md#m15-microsoft-accounts-and-exchange) (Microsoft).

## Design and product

| Guide                                                                  | What it covers                                                     |
| ---------------------------------------------------------------------- | ------------------------------------------------------------------ |
| [Interface design](philosophy/designs.md)                              | The current shell and panels, and the planned Plasma Impresario UI |
| [Scope and objective](philosophy/scope.md)                             | Target workflows and product boundaries                            |
| [Compatibility baseline](philosophy/compatibility.md)                  | Target environment, dependencies and verification limits           |
| ![Recommended][recommended] [Inspirations](philosophy/inspirations.md) | Mail-client and Plasma influences                                  |

## Integrations

| Guide                                                                              | What it covers                                                                    |
| ---------------------------------------------------------------------------------- | --------------------------------------------------------------------------------- |
| [Integrations overview](integrations/README.md)                                    | Which roadmap milestones each integration guide feeds                             |
| [KDE Plasma integration](integrations/kde-plasma.md)                               | Desktop services, Plasma widgets and KDE conventions                              |
| [Plasma Opus integration](integrations/plasma-opus.md)                             | File dialogs, attachments, workspaces, shared themes and Vim mode                 |
| [Shared design system with Plasma Opus](integrations/plasma-opus-design-system.md) | The appearance contract shared with Plasma Opus: tokens, profile format and rules |
| [Mail providers](integrations/providers.md)                                        | Setting up Gmail, Outlook.com, Microsoft 365 and generic IMAP and SMTP accounts   |
| ![Planned][planned] [Microsoft accounts and Exchange](integrations/microsoft.md)   | Outlook.com, Microsoft 365 and Exchange Server planning for M15                   |
| [External services](integrations/external-services.md)                             | What leaves the application, where it goes and which user action comes first      |

## Specifications and references

| Guide                                                                        | What it covers                                                    |
| ---------------------------------------------------------------------------- | ----------------------------------------------------------------- |
| ![Development][development] [Refinement plans](refinements/README.md)        | Release-quality review areas and acceptance criteria for M13      |
| ![Planned][planned] [Menu specifications](refinements/menus/README.md)       | Proposed application and context menus, mapped to today's actions |
| ![Planned][planned] [Toolbar specifications](refinements/toolbars/README.md) | Proposed toolbars, mapped to today's actions                      |
| [Backend parity](parity/backend.md)                                          | Current IMAP, sync and account behavior against parity targets    |
| [UI parity](parity/ui.md)                                                    | Current mail interface against parity targets                     |

<details>
<summary>Refinement areas (M13)</summary>

| Plan                                                                                             | What it refines                                                            |
| ------------------------------------------------------------------------------------------------ | -------------------------------------------------------------------------- |
| [00 Cross-product quality](refinements/00-cross-product-quality.md)                              | The quality bar and acceptance criteria that apply across all areas        |
| [01 Shell and interaction](refinements/01-shell-and-interaction.md)                              | Navigation, panes, layouts, keyboard flow and general interaction          |
| [02 Accounts, sync and storage](refinements/02-accounts-sync-and-storage.md)                     | Account setup, authentication, providers, folder sync and storage          |
| [03 Mail organization and triage](refinements/03-mail-organization-and-triage.md)                | Inbox organization, folder navigation, selection, counts and quick actions |
| [04 Reading, composition and attachments](refinements/04-reading-composition-and-attachments.md) | Rendering, conversation navigation, compose and reply flows, attachments   |
| [05 Search, sorting and automation](refinements/05-search-sorting-and-automation.md)             | Search, saved filters, sorting, threading and rules                        |
| [06 Security and privacy](refinements/06-security-and-privacy.md)                                | Credentials, remote content, attachment safety and ClamAV                  |
| [07 Settings and notifications](refinements/07-settings-and-notifications.md)                    | Settings organization, defaults, workspace preferences and notifications   |
| [08 Desktop, services and assets](refinements/08-desktop-services-and-assets.md)                 | KDE and Plasma integration, provider behavior and Nextcloud assets         |
| [09 Calendar and contacts](refinements/09-calendar-and-contacts.md)                              | Criteria for potential calendar, scheduling and contacts work              |
| [10 Notes, journal and workspaces](refinements/10-notes-journal-and-workspaces.md)               | Criteria for potential notes, journal, editor and cross-app workspaces     |

</details>

<details>
<summary>Menu specifications</summary>

| Menu                                                               | Where it appears                                  |
| ------------------------------------------------------------------ | ------------------------------------------------- |
| [Application menu](refinements/menus/app-menu.md)                  | The top-level menu bar, mapped to today's actions |
| [Account tree](refinements/menus/account-tree-context-menu.md)     | Right-clicking an account in the folder sidebar   |
| [Folder tree](refinements/menus/folder-tree-context-menu.md)       | Right-clicking a mailbox or folder                |
| [Message list](refinements/menus/message-list-context-menu.md)     | Right-clicking one or more message rows           |
| [Message header](refinements/menus/message-header-context-menu.md) | The message header row or metadata region         |
| [Reading pane](refinements/menus/reading-pane-context-menu.md)     | Right-clicking in the reader or on its content    |
| [Attachment](refinements/menus/attachment-context-menu.md)         | Right-clicking an attachment                      |
| [Compose](refinements/menus/compose-context-menu.md)               | Right-clicking in the composer editor             |
| [System tray](refinements/menus/system-tray-context-menu.md)       | The Plasma tray icon's context menu               |

</details>

<details>
<summary>Toolbar specifications</summary>

| Toolbar                                                           | Where it appears                                   |
| ----------------------------------------------------------------- | -------------------------------------------------- |
| [Navigation toolbar](refinements/toolbars/main-window-toolbar.md) | The main window's icon toolbar, docked at the left |
| [Message list](refinements/toolbars/message-list-toolbar.md)      | Above the message list                             |
| [Reading pane](refinements/toolbars/reading-pane-toolbar.md)      | Above the reader                                   |
| [Attachment](refinements/toolbars/attachment-toolbar.md)          | Attachment actions in the reader                   |
| [Compose](refinements/toolbars/compose-toolbar.md)                | The message composer                               |

</details>

> [!NOTE]
>
> Trojitá is the primary parity reference and Kontact the secondary one. Rows
> marked ![Planned][planned] are targets, not current behavior; the
> [interface design](philosophy/designs.md#current-interface) guide and the
> [features](FEATURES.md) describe what works today.

## Screenshots

[`screenshots/`](screenshots/) holds layout screenshots captured by
`test_LiveImapPanels` against a synthetic mailbox in the headless dev
container. They show the container's default Qt style, not a Plasma theme.
See [live mail, screenshots and a VNC
view](../CONTRIBUTING.md#live-mail-screenshots-and-a-vnc-view) to regenerate
them.

| Screenshot                                                                  | Shows                                                                         |
| --------------------------------------------------------------------------- | ----------------------------------------------------------------------------- |
| [Compact layout](screenshots/mail-shell-compact.png)                        | List stacked above the reader, Attachments panel below the reader             |
| [Wide layout with side panels](screenshots/mail-shell-wide-side-panels.png) | Message Details, Contacts and Related Messages in the right column            |
| [Panels around the reader](screenshots/mail-shell-panels-around-reader.png) | Details on the left, contacts on the right, attachments and related in footer |

## Historical archive

[Archived Trojitá documents](old/README.md) preserve earlier specifications,
protocol notes, research and user guidance. Treat them as historical context;
the current source, build configuration and the documents above define
present behavior.

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[completed]: https://img.shields.io/badge/Completed-2da44e
[defined]: https://img.shields.io/badge/Defined-57606a
[development]: https://img.shields.io/badge/Development-9a6700
[limitation]: https://img.shields.io/badge/Limitation-bc4c00
[merged]: https://img.shields.io/badge/Merged-8250df
[needs-verification]: https://img.shields.io/badge/Needs_verification-0969da
[planned]: https://img.shields.io/badge/Planned-6e7781
[recommended]: https://img.shields.io/badge/Recommended-1b7c83
