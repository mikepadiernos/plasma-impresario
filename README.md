<p align="center">
  <img src="src/icons/plasma-impresario.svg" width="180" height="180"
    alt="Plasma Impresario envelope and golden spiral icon">
</p>

<h1 align="center">Plasma Impresario</h1>

<p align="center">
  <strong>A focused IMAP mail client for the KDE Plasma desktop</strong><br>
  Forked from Trojitá · C++20 · Qt 6 · KDE Frameworks 6
</p>

<p align="center">
  <img alt="KDE Plasma only" src="https://img.shields.io/badge/KDE_Plasma-only-1d99f3?logo=kde&logoColor=white">
  <img alt="Qt 6.7 or later" src="https://img.shields.io/badge/Qt-6.7%2B-41cd52?logo=qt&logoColor=white">
  <img alt="KDE Frameworks 6.26 or later" src="https://img.shields.io/badge/KF6-6.26%2B-1d99f3?logo=kde&logoColor=white">
  <img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-00599c?logo=cplusplus&logoColor=white">
  <img alt="Licensed under GPL v2 or v3" src="https://img.shields.io/badge/license-GPL_v2%20%7C%20v3-blue">
  <img alt="Status: in development" src="https://img.shields.io/badge/status-in_development-orange">
</p>

<p align="center">
  <a href="#highlights"><strong>Highlights</strong></a> ·
  <a href="#screenshots"><strong>Screenshots</strong></a> ·
  <a href="#install"><strong>Install</strong></a> ·
  <a href="#build-from-source"><strong>Build</strong></a> ·
  <a href="#project-status"><strong>Status</strong></a> ·
  <a href="docs/FEATURES.md"><strong>Features</strong></a> ·
  <a href="docs/ROADMAP.md"><strong>Roadmap</strong></a> ·
  <a href="docs/README.md"><strong>Docs</strong></a>
</p>

Plasma Impresario turns the Trojitá IMAP client into a Plasma-native mail
application for focused reading, account management and desktop integration.
It runs on KDE Plasma only; other desktop environments are outside its
[scope](docs/philosophy/scope.md).

> [!IMPORTANT]
>
> Plasma Impresario is in development. Milestones M01–M12 are merged into
> `main` and verified with offscreen tests and disposable mail and Nextcloud
> servers. Nothing has been checked in a real Plasma session yet
> ([M14](docs/ROADMAP.md#m14-real-plasma-session-verification)), and the
> release is [not ready](docs/RELEASE.md#release-decision).

## Contents

- [Highlights](#highlights)
- [Screenshots](#screenshots)
- [Install](#install)
- [Build from source](#build-from-source)
- [Project status](#project-status)
- [Product direction](#product-direction)
- [Documentation](#documentation)
- [Contributing and security](#contributing-and-security)
- [Application icon](#application-icon)
- [License](#license)

## Highlights

What works in `main` today, one line per area. [Features](docs/FEATURES.md)
has the full tables, the milestone that added each behavior, how it was
verified and its limits.

| Area                                                                                     | In short                                                                                                    |
| ---------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------- |
| [Trojitá foundation](docs/FEATURES.md#trojitá-foundation)                                | IMAP sync, offline modes, caching, threading, HTML reading and composing, ported to Qt 6 and KF6            |
| [Accounts and providers](docs/FEATURES.md#accounts-and-providers)                        | Several IMAP, POP3 and JMAP accounts in one window, identities, Google and Microsoft OAuth, autodiscovery   |
| [Shell and navigation](docs/FEATURES.md#shell-and-navigation)                            | Left, main and right columns, Compact, Wide and One At a Time layouts, movable panels and shareable keymaps |
| [Mail operations and triage](docs/FEATURES.md#mail-operations-and-triage)                | Unified Inbox and Spam, archive, move, flag, filters, Group By, batch selection and undoable trash          |
| [Reading and conversations](docs/FEATURES.md#reading-and-conversations)                  | A reader action bar, conversation steps, link and remote-content warnings, signature results                |
| [Composing and sending](docs/FEATURES.md#composing-and-sending)                          | Replies from the right account, a persistent outbox that never sends twice, crash-safe drafts               |
| [Searching and saved searches](docs/FEATURES.md#searching-and-saved-searches)            | Quick search across folders and accounts, saved searches, an opt-in offline index with facets and snippets  |
| [Rules, notifications and activity](docs/FEATURES.md#rules-notifications-and-activity)   | Ordered rules with previews, one notification per account and an Activity window with Retry                 |
| [Desktop integration](docs/FEATURES.md#desktop-integration)                              | Tray and background mode, KRunner, Plasma widgets, `mailto:` and `mid:` links, a My Day panel               |
| [Settings, themes and accessibility](docs/FEATURES.md#settings-themes-and-accessibility) | Per-account and per-folder settings, workspaces, Plasma colors by default and portable theme profiles       |
| [Nextcloud](docs/FEATURES.md#nextcloud)                                                  | Browse files, attach or link them, save attachments to Nextcloud and check share links before sending       |
| [Reliability and release quality](docs/FEATURES.md#reliability-and-release-quality)      | Retries, consistent counts, batched header loading, sanitizer runs and a release gate                       |

The [command-line options](docs/FEATURES.md#command-line) open the composer,
a message by Message-ID, a separate profile or a Nextcloud share link.

## Screenshots

Captured by `test_LiveImapPanels` against a synthetic mailbox in the headless
[dev container](CONTRIBUTING.md#live-mail-screenshots-and-a-vnc-view), so they
show the container's default Qt style rather than a Plasma theme.

<p align="center">
  <img src="docs/screenshots/mail-shell-compact.png" width="900"
    alt="Compact layout: folder tree on the left, message list stacked above
    the reader, and the Attachments panel below the reader">
  <br>
  <em>Compact layout with the Attachments panel below the reader</em>
</p>

<details>
<summary>More layouts</summary>

<p align="center">
  <img src="docs/screenshots/mail-shell-wide-side-panels.png" width="900"
    alt="Wide layout: message list beside the reader, with Message Details,
    Contacts and Related Messages panels in the right column">
  <br>
  <em>Wide layout with Message Details, Contacts and Related Messages
  in the right column</em>
</p>

<p align="center">
  <img src="docs/screenshots/mail-shell-panels-around-reader.png" width="900"
    alt="Panels around the reader: Message Details in the left column,
    Contacts in the right column, Attachments and Related Messages in the
    footer">
  <br>
  <em>Panels around the reader: details on the left, contacts on the right,
  attachments and related messages in the footer</em>
</p>

</details>

## Install

```bash
git clone https://github.com/mikepadiernos/plasma-impresario.git
cd plasma-impresario
./install.sh --install-deps --default
```

This installs the distribution's packages, builds a release, installs it for
the current user under `~/.local` and makes Plasma Impresario the default mail
client. Each step is optional:

| Command                       | What it does                                                                       |
| ----------------------------- | ---------------------------------------------------------------------------------- |
| `./install.sh`                | Build and install under `~/.local`; no root needed                                 |
| `./install.sh --check`        | Configure only: report missing dependencies and which optional features build      |
| `./install.sh --deps`         | Print the packages this distribution needs, then stop                              |
| `./install.sh --install-deps` | Install missing packages with the distribution's package manager first (uses sudo) |
| `./install.sh --default`      | Also open `mailto:` and `mid:` links in Plasma Impresario                          |
| `./install.sh --uninstall`    | Remove the installation; settings, stored passwords, the cache and local mail stay |

The installer knows Arch, Fedora, Debian and Ubuntu, and openSUSE. The
[installation guide](docs/INSTALL.md) covers every
[option](docs/INSTALL.md#options), the
[packages by distribution](docs/INSTALL.md#requirements-by-distribution),
[updating](docs/INSTALL.md#updating-plasma-impresario),
[uninstalling](docs/INSTALL.md#uninstalling) and
[troubleshooting](docs/INSTALL.md#launch-and-troubleshooting).

> [!WARNING]
>
> Qt WebEngine is on by default. A build without it
> (`./install.sh --without-webengine` or `-DWITH_WEBENGINE=OFF`) cannot
> display message contents.

## Build from source

**Requirements:** CMake, Ninja, a C++20 compiler, Qt 6.7 or later and KDE
Frameworks 6.26 or later. The [compatibility
baseline](docs/philosophy/compatibility.md) lists the optional plugins.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
./build/plasma-impresario
```

Tests are built by default (`BUILD_TESTING=ON`). The installer uses its own
`build-install/` tree, so it never reconfigures this development `build/`.

> [!TIP]
>
> On hosts without Plasma, such as macOS, build and test in the headless
> Fedora container under `tools/dev-container/`; see
> [building outside Plasma](CONTRIBUTING.md#building-outside-plasma). It can
> also run a disposable mail server, capture screenshots and offer a VNC view.
> The [stabilization gate](docs/quality/stabilization-gate.md) and
> [release gate](docs/quality/release-gate.md) run there. Desktop integration still
> needs a real Plasma session.

## Project status

As of 2026-11-30. **Done** counts roadmap features whose issues are
![Completed][completed] or ![Merged][merged] on the
[project board](https://github.com/users/mikepadiernos/projects/4); **Board**
is the status of the milestone's parent issue.

| Milestone                                                                                    | Done                                                                 | Board                       | Notes                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                              |
| -------------------------------------------------------------------------------------------- | -------------------------------------------------------------------- | --------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| [M01](docs/ROADMAP.md#m01-kde--qt6-compatibility-baseline) KDE / Qt 6 baseline               | ![19 of 19 done](https://img.shields.io/badge/19%2F19-100%25-1a7f37) | ![Merged][merged]           | Builds, installs and launches with Qt 6 and KF6                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    |
| [M02](docs/ROADMAP.md#m02-shell-accounts-and-core-mailbox-foundation) Shell and accounts     | ![14 of 14 done](https://img.shields.io/badge/14%2F14-100%25-1a7f37) | ![Merged][merged]           | Checks in a real Plasma session moved to M14                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       |
| [M03](docs/ROADMAP.md#m03-mail-operations-sorting-and-folder-management) Mail operations     | ![12 of 12 done](https://img.shields.io/badge/12%2F12-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #440](https://github.com/mikepadiernos/plasma-impresario/pull/440); destructive actions verified against a live server                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                               |
| [M04](docs/ROADMAP.md#m04-reading-and-conversation-flow) Reading and conversations           | ![15 of 15 done](https://img.shields.io/badge/15%2F15-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #451](https://github.com/mikepadiernos/plasma-impresario/pull/451)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   |
| [M05](docs/ROADMAP.md#m05-search-and-indexing) Search and indexing                           | ![24 of 24 done](https://img.shields.io/badge/24%2F24-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #455](https://github.com/mikepadiernos/plasma-impresario/pull/455)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   |
| [M06](docs/ROADMAP.md#m06-desktop-integration-and-provider-support) Desktop integration      | ![26 of 26 done](https://img.shields.io/badge/26%2F26-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #489](https://github.com/mikepadiernos/plasma-impresario/pull/489)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   |
| [M07](docs/ROADMAP.md#m07-output-notifications-and-rules-automation) Rules and notifications | ![11 of 11 done](https://img.shields.io/badge/11%2F11-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #493](https://github.com/mikepadiernos/plasma-impresario/pull/493)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   |
| [M08](docs/ROADMAP.md#m08-settings-and-workspace-configuration) Settings and workspaces      | ![15 of 15 done](https://img.shields.io/badge/15%2F15-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #500](https://github.com/mikepadiernos/plasma-impresario/pull/500)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   |
| [M09](docs/ROADMAP.md#m09-themes-and-branding-foundation) Themes and branding                | ![32 of 32 done](https://img.shields.io/badge/32%2F32-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #504](https://github.com/mikepadiernos/plasma-impresario/pull/504)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   |
| [M10](docs/ROADMAP.md#m10-reliability-sync-and-notification-quality) Reliability and sync    | ![12 of 12 done](https://img.shields.io/badge/12%2F12-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #510](https://github.com/mikepadiernos/plasma-impresario/pull/510)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   |
| [M11](docs/ROADMAP.md#m11-release-readiness-and-polish) Release readiness                    | ![10 of 10 done](https://img.shields.io/badge/10%2F10-100%25-1a7f37) | ![Merged][merged]           | Merged in [PR #513](https://github.com/mikepadiernos/plasma-impresario/pull/513)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   |
| [M12](docs/ROADMAP.md#m12-nextcloud-and-digital-asset-management) Nextcloud                  | ![7 of 7 done](https://img.shields.io/badge/7%2F7-100%25-1a7f37)     | ![Merged][merged]           | Merged in [PR #516](https://github.com/mikepadiernos/plasma-impresario/pull/516)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   |
| [M13](docs/ROADMAP.md#m13-refinements) Refinements                                           | ![23 of 92 done](https://img.shields.io/badge/23%2F92-25%25-9a6700)  | ![Development][development] | In progress on `feature/m13-refinements`: M13.01 quality, [#143](https://github.com/mikepadiernos/plasma-impresario/issues/143)–[#146](https://github.com/mikepadiernos/plasma-impresario/issues/146), [#18](https://github.com/mikepadiernos/plasma-impresario/issues/18), [#147](https://github.com/mikepadiernos/plasma-impresario/issues/147), [#148](https://github.com/mikepadiernos/plasma-impresario/issues/148), [#483](https://github.com/mikepadiernos/plasma-impresario/issues/483), [#17](https://github.com/mikepadiernos/plasma-impresario/issues/17), [#19](https://github.com/mikepadiernos/plasma-impresario/issues/19), [#16](https://github.com/mikepadiernos/plasma-impresario/issues/16), [#142](https://github.com/mikepadiernos/plasma-impresario/issues/142) and [#20](https://github.com/mikepadiernos/plasma-impresario/issues/20) done, so M13.01 is complete; M13.08 settings; [#553](https://github.com/mikepadiernos/plasma-impresario/issues/553)–[#556](https://github.com/mikepadiernos/plasma-impresario/issues/556), [#188](https://github.com/mikepadiernos/plasma-impresario/issues/188)–[#193](https://github.com/mikepadiernos/plasma-impresario/issues/193) done, [#194](https://github.com/mikepadiernos/plasma-impresario/issues/194) in review, [#195](https://github.com/mikepadiernos/plasma-impresario/issues/195) in development and [#196](https://github.com/mikepadiernos/plasma-impresario/issues/196) defined |
| [M14](docs/ROADMAP.md#m14-real-plasma-session-verification) Real Plasma session checks       | ![0 of 5 done](https://img.shields.io/badge/0%2F5-0%25-6e7781)       | ![Defined][defined]         | Needs a real Plasma session                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        |
| [M15](docs/ROADMAP.md#m15-microsoft-accounts-and-exchange) Microsoft accounts                | ![0 of 24 done](https://img.shields.io/badge/0%2F24-0%25-6e7781)     | ![Backlog][backlog]         | Blocked on the Microsoft app registration ([#396](https://github.com/mikepadiernos/plasma-impresario/issues/396)); see [TODO](docs/TODO.md#m15-microsoft-milestone)                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                |

The [roadmap overview](docs/ROADMAP.md#milestones-at-a-glance) tracks every
milestone, and [pending tasks](docs/TODO.md#in-progress) record what each one
is waiting on.

## Product direction

The [roadmap](docs/ROADMAP.md) puts reliable mail and account boundaries
first, then search, desktop and provider integration, automation, settings,
themes and release quality. Real Plasma session checks run alongside as M14.

```mermaid
flowchart TD
    A[M01-M04 foundations: baseline, shell and accounts, operations, reading] --> B[M05-M08 search, desktop integration, providers, automation and settings, merged]
    B --> C[M09 themes and branding, merged]
    C --> D[M10 reliability and the stabilization gate, merged]
    D --> H[M11 release readiness and the release gate, merged]
    H --> I[M12 Nextcloud files and share links, merged]
    I --> F[M13 refinements, in progress]
    F --> E[M15 Microsoft accounts and Exchange]
    A -.-> G[M14 real Plasma session checks]
```

[Plasma Opus](docs/integrations/plasma-opus.md) is the companion file
manager. The two apps share themes through theme profiles and match their Vim
mode settings through each other's keymap files, and are planned to share file
dialogs and workspace context.

## Documentation

| Start with                                          | For                                                                                 |
| --------------------------------------------------- | ----------------------------------------------------------------------------------- |
| [Documentation hub](docs/README.md)                 | Every guide, grouped by purpose                                                     |
| [Features](docs/FEATURES.md)                        | What works today by area, with milestones, verification and limits                  |
| [Installation](docs/INSTALL.md)                     | Supported platforms, installer options, updates, data locations and troubleshooting |
| [Roadmap](docs/ROADMAP.md)                          | Milestones, status and issue links                                                  |
| [Pending tasks](docs/TODO.md)                       | Blockers, verification records and handoffs                                         |
| [Bugs](docs/BUGS.md) and [caveats](docs/CAVEATS.md) | Reported issues, limitations and security guidance                                  |
| [Release readiness](docs/RELEASE.md)                | Release criteria, known issues and the caveat triage                                |
| [Interface design](docs/philosophy/designs.md)      | The current shell and the planned Plasma Impresario design                          |

## Contributing and security

[Contributing](CONTRIBUTING.md) covers the board workflow, branches and
commits, code conventions, the dev container and the documentation style.
Report vulnerabilities privately as described in the
[security policy](SECURITY.md), not in public issues.

## Application icon

The [application icon](src/icons/plasma-impresario.svg) combines an envelope
with the Plasma Opus golden spiral. The application and its desktop entry use
it.

## License

Plasma Impresario keeps Trojitá's license: GPL version 2, or (at your option)
version 3 or any later version accepted by the membership of KDE e.V. See
[LICENSE](LICENSE).

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[completed]: https://img.shields.io/badge/Completed-2da44e
[defined]: https://img.shields.io/badge/Defined-57606a
[development]: https://img.shields.io/badge/Development-9a6700
[merged]: https://img.shields.io/badge/Merged-8250df
