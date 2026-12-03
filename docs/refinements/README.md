# Refinements

**[Documentation](../README.md)** ·
**[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Menus](menus/README.md)** ·
**[Toolbars](toolbars/README.md)** ·
**[Interface design](../philosophy/designs.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

These plans define the release-quality pass of roadmap milestone
[M13: Refinements](../ROADMAP.md#m13-refinements), which follows the core mail
and integration work and comes before
[M14: Real Plasma session verification](../ROADMAP.md#m14-real-plasma-session-verification)
and
[M15: Microsoft accounts and Exchange](../ROADMAP.md#m15-microsoft-accounts-and-exchange).
Each numbered plan covers one M13 subsection, and the
[acceptance map](acceptance.md) records how each area is tested and its latest
result. Board statuses are as of 2026-12-01.

Legend: ![Backlog][backlog] on the project board, not started ·
![Exists][exists] in the current code on `main` · ![Planned][planned] not
implemented yet

> [!NOTE]
>
> Refinement plans are proposals and acceptance criteria. They do not change
> roadmap status by themselves; the [roadmap](../ROADMAP.md) owns scope and the
> [project board](https://github.com/users/mikepadiernos/projects/4) owns
> status.

## Quality areas

M13 progress: ![38 of 92 done](https://img.shields.io/badge/38%2F92-41%25-9a6700)
— parent issue
[#15](https://github.com/mikepadiernos/plasma-impresario/issues/15).

File numbers 00–10 map to roadmap subsections M13.01–M13.11. The parent issue
[#15](https://github.com/mikepadiernos/plasma-impresario/issues/15) and
M13.08 are in Development, where work started on 2026-11-29. M13.01 and M13.02
joined them on 2026-11-30, and M13.09 to M13.11 on 2026-12-01. Every M13.01 and
M13.08 item is checked, and their feature issues are Completed. The criteria issues
[#201](https://github.com/mikepadiernos/plasma-impresario/issues/201),
[#203](https://github.com/mikepadiernos/plasma-impresario/issues/203) and
[#204](https://github.com/mikepadiernos/plasma-impresario/issues/204) to
[#213](https://github.com/mikepadiernos/plasma-impresario/issues/213) are Completed.
M13.03 to M13.07 are Defined.

| File                                                                                  | Subsection                              | Parent                                                              | Board                       | Focus                                              |
| ------------------------------------------------------------------------------------- | --------------------------------------- | ------------------------------------------------------------------- | --------------------------- | -------------------------------------------------- |
| [00 Cross-product quality](00-cross-product-quality.md)                               | [M13.01](../ROADMAP.md#m13-refinements) | [#60](https://github.com/mikepadiernos/plasma-impresario/issues/60) | ![Development][development] | Acceptance, benchmarks and regression coverage     |
| [01 Shell and interaction](01-shell-and-interaction.md)                               | [M13.02](../ROADMAP.md#m13-refinements) | [#21](https://github.com/mikepadiernos/plasma-impresario/issues/21) | ![Development][development] | Navigation, panes, focus and keyboard flow         |
| [02 Accounts, sync, and storage](02-accounts-sync-and-storage.md)                     | [M13.03](../ROADMAP.md#m13-refinements) | [#22](https://github.com/mikepadiernos/plasma-impresario/issues/22) | ![Defined][defined]         | Setup, authentication, recovery and cache behavior |
| [03 Mail organization and triage](03-mail-organization-and-triage.md)                 | [M13.04](../ROADMAP.md#m13-refinements) | [#23](https://github.com/mikepadiernos/plasma-impresario/issues/23) | ![Defined][defined]         | Folders, lists, unread state and bulk actions      |
| [04 Reading, composition, and attachments](04-reading-composition-and-attachments.md) | [M13.05](../ROADMAP.md#m13-refinements) | [#24](https://github.com/mikepadiernos/plasma-impresario/issues/24) | ![Defined][defined]         | Reader, composer, drafts and attachments           |
| [05 Search, sorting, and automation](05-search-sorting-and-automation.md)             | [M13.06](../ROADMAP.md#m13-refinements) | [#25](https://github.com/mikepadiernos/plasma-impresario/issues/25) | ![Defined][defined]         | Search, threading, sorting and rules               |
| [06 Security and privacy](06-security-and-privacy.md)                                 | [M13.07](../ROADMAP.md#m13-refinements) | [#26](https://github.com/mikepadiernos/plasma-impresario/issues/26) | ![Defined][defined]         | Credentials, remote content and attachment safety  |
| [07 Settings and notifications](07-settings-and-notifications.md)                     | [M13.08](../ROADMAP.md#m13-refinements) | [#27](https://github.com/mikepadiernos/plasma-impresario/issues/27) | ![Development][development] | Preferences and background feedback                |
| [08 Desktop, services, and assets](08-desktop-services-and-assets.md)                 | [M13.09](../ROADMAP.md#m13-refinements) | [#28](https://github.com/mikepadiernos/plasma-impresario/issues/28) | ![Development][development] | Plasma, providers and Nextcloud                    |
| [09 Calendar and contacts](09-calendar-and-contacts.md)                               | [M13.10](../ROADMAP.md#m13-refinements) | [#29](https://github.com/mikepadiernos/plasma-impresario/issues/29) | ![Development][development] | Scheduling and contact workflows                   |
| [10 Notes, journal, and workspaces](10-notes-journal-and-workspaces.md)               | [M13.11](../ROADMAP.md#m13-refinements) | [#30](https://github.com/mikepadiernos/plasma-impresario/issues/30) | ![Development][development] | Notes, editor context and workspaces               |

> [!TIP]
>
> The roadmap lists M13.01–M13.11 as bold items inside the
> [M13 section](../ROADMAP.md#m13-refinements), not as headings, so links point
> to that section. Board issue titles carry the "M13:" prefix; match issues by
> number.

Every numbered plan uses the same layout:

1. a key-facts table with the subsection, parent issue, board status and item
   count
2. **Goal**
3. **Acceptance criteria**, quoted from the roadmap
4. **Current baseline**, what exists today, checked against `src/`
5. **Refinements**, each with its feature issue
6. **Refinement criteria**, the rules each refinement must meet, where defined
7. **Related caveats and issues**

## Interface specifications

These specifications support the M13.02 shell and interaction work and, for
the reader, composer and attachment toolbars, M13.05. Each one marks which
actions ![Exists][exists] in the current code and which are
![Planned][planned] only. Nothing has been checked in a real Plasma session;
that is M14 work.

| Specification                  | Scope                                                         | Status                                                 |
| ------------------------------ | ------------------------------------------------------------- | ------------------------------------------------------ |
| [Menus](menus/README.md)       | Application menu bar and eight context menus                  | Mixed: ![Exists][exists] and ![Planned][planned] items |
| [Toolbars](toolbars/README.md) | Navigation, message list, reader, compose and attachment bars | Mixed: ![Exists][exists] and ![Planned][planned] items |

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[defined]: https://img.shields.io/badge/Defined-57606a
[development]: https://img.shields.io/badge/Development-9a6700
[exists]: https://img.shields.io/badge/Exists-1a7f37
[planned]: https://img.shields.io/badge/Planned-6e7781
