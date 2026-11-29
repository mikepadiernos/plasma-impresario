# Integrations

**[Documentation](../README.md)** · **[Roadmap](../ROADMAP.md)** ·
**[Caveats](../CAVEATS.md)** · **[Pending tasks](../TODO.md)** ·
**[Scope](../philosophy/scope.md)**

This hub lists the integration guides. Each guide is the source of truth for
how Plasma Impresario works with one desktop, companion app, provider or
service: what it does today, what is planned and how to verify it. The current
mail baseline is in the [UI](../parity/ui.md) and
[backend](../parity/backend.md) parity guides. Statuses are as of 2026-11-29.

Legend: ![Offscreen tests][offscreen] · ![Needs verification][needs-verification]
· ![Planned][planned] · ![Blocked][blocked]

## Guides

| Guide                                                | Source of truth for                                                                                                    | Status                                    | Current state                                                                                                                                                                             | Roadmap                                                                                                                                                                                                                                                                                                                                        |
| ---------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------- | ----------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [KDE Plasma](kde-plasma.md)                          | Desktop services, KDE conventions, session and window behavior, credentials                                            | ![Needs verification][needs-verification] | In place and covered offscreen; nothing checked in a real Plasma session yet. A `pass` password plugin is planned ([#533](https://github.com/mikepadiernos/plasma-impresario/issues/533)) | [M05](../ROADMAP.md#m05-search-and-indexing), [M06](../ROADMAP.md#m06-desktop-integration-and-provider-support), [M13](../ROADMAP.md#m13-refinements), [M14](../ROADMAP.md#m14-real-plasma-session-verification)                                                                                                                               |
| [Plasma Opus](plasma-opus.md)                        | Workflows with the Plasma Opus file manager: files, search, workspaces, themes, keymaps and planned productivity flows | ![Needs verification][needs-verification] | File handoff, search, workspaces, theme and keymap exchange are implemented but not tried with Plasma Opus; calendar, contacts and notes flows are planned                                | [M05](../ROADMAP.md#m05-search-and-indexing), [M06](../ROADMAP.md#m06-desktop-integration-and-provider-support), [M08](../ROADMAP.md#m08-settings-and-workspace-configuration), [M09](../ROADMAP.md#m09-themes-and-branding-foundation), [M12](../ROADMAP.md#m12-nextcloud-and-digital-asset-management), [M13](../ROADMAP.md#m13-refinements) |
| [Shared design system](plasma-opus-design-system.md) | Appearance tokens, the theme profile format, alias mapping, validation and fallback rules shared with Plasma Opus      | ![Offscreen tests][offscreen]             | Contract taken from both apps' code; the round trip between the two apps is not verified yet ([#531](https://github.com/mikepadiernos/plasma-impresario/issues/531))                      | [M09](../ROADMAP.md#m09-themes-and-branding-foundation), [M13](../ROADMAP.md#m13-refinements)                                                                                                                                                                                                                                                  |
| [Microsoft](microsoft.md)                            | Outlook.com, Microsoft 365 and Exchange accounts: sign-in, mail, calendar, contacts, tasks and files                   | ![Blocked][blocked]                       | OAuth for IMAP and SMTP only; the rest is planned and waits for the Microsoft app registration ([#396](https://github.com/mikepadiernos/plasma-impresario/issues/396))                    | [M15](../ROADMAP.md#m15-microsoft-accounts-and-exchange)                                                                                                                                                                                                                                                                                       |
| [Mail providers](providers.md)                       | Setup, sign-in, server features and limits for Gmail, Outlook.com, Microsoft 365, generic IMAP and SMTP, POP3 and JMAP | ![Needs verification][needs-verification] | Covered offscreen and against local test servers; not tried with real provider accounts                                                                                                   | [M06](../ROADMAP.md#m06-desktop-integration-and-provider-support), [M14](../ROADMAP.md#m14-real-plasma-session-verification)                                                                                                                                                                                                                   |
| [External services](external-services.md)            | What may leave the application, where it goes and after which action; the register of every source file that sends out | ![Offscreen tests][offscreen]             | Rules defined; `test_ExternalExposure` keeps the register in step with `src/`                                                                                                             | [M06](../ROADMAP.md#m06-desktop-integration-and-provider-support)                                                                                                                                                                                                                                                                              |

```mermaid
flowchart TD
    Hub[Integrations hub] --> Plasma[KDE Plasma]
    Hub --> Opus[Plasma Opus]
    Hub --> Providers[Mail providers]
    Hub --> External[External services]
    Opus --> Design[Shared design system]
    Providers --> Microsoft[Microsoft]
    Plasma --> External
```

The diagram shows which guide defers to which: the Plasma Opus guide links to
the design system for the token and profile contract, the providers guide to
the Microsoft guide for Microsoft accounts, and the KDE Plasma guide to
external services for what desktop services receive.

## How the guides are organized

Every guide has the same skeleton:

1. **Intro:** what the guide owns and the milestones it covers.
2. **Status table:** each area with a status badge, its current behavior,
   checked against `src/` and `tests/`, and its roadmap milestone.
3. **Area sections:** **What** the integration should do, **How** to build it,
   **Recommendations**, what the client does **Today** where that differs from
   the plan, and how to **Verify** it.

Planned work carries ![Planned][planned] and a milestone or issue; it is never
described as current behavior.

> [!IMPORTANT]
>
> An integration is complete only when authentication, error recovery, privacy
> behavior and offline or unavailable-service handling are all defined.

[blocked]: https://img.shields.io/badge/Blocked-cf222e
[needs-verification]: https://img.shields.io/badge/Needs_verification-0969da
[offscreen]: https://img.shields.io/badge/Offscreen_tests-0969da
[planned]: https://img.shields.io/badge/Planned-6e7781
