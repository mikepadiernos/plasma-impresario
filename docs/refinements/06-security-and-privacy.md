# Security and privacy refinement

**[Documentation](../README.md)** ·
**[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Refinements](README.md)** ·
**[Previous:
Search, sorting, and automation](05-search-sorting-and-automation.md)** ·
**[Next: Settings and notifications](07-settings-and-notifications.md)** ·
**[Security caveats](../CAVEATS.md#security-and-data-protection)** ·
**[External services](../integrations/external-services.md)**

This page is the source of truth for the M13.07 plan: its goal, acceptance
criteria and current baseline. The [roadmap](../ROADMAP.md#m13-refinements)
owns the item list and the
[project board](https://github.com/users/mikepadiernos/projects/4) owns status;
statuses are as of 2026-11-29.

Legend: ![Backlog][backlog] on the project board, not started

| Roadmap subsection                                            | Parent issue                                                        | Board               | Items        |
| ------------------------------------------------------------- | ------------------------------------------------------------------- | ------------------- | ------------ |
| [M13.07: Security and privacy](../ROADMAP.md#m13-refinements) | [#26](https://github.com/mikepadiernos/plasma-impresario/issues/26) | ![Backlog][backlog] | 8, none done |

## Goal

Refine credential handling, remote-content controls, attachment safety, ClamAV
and spam feedback and privacy settings so that security and privacy choices
stay visible and explicit, and the app never claims protection it did not
perform.

## Acceptance criteria

- User security and privacy choices are visible, explicit, and recoverable.
- Remote content and external links remain controlled by the user.
- Security state and scan outcomes are understandable without claiming
  successful protection that was not performed.
- Sensitive data remains protected in settings, logs, and temporary files.

## Current baseline

No M13.07 work has started. The protections it refines:

- **Passwords:** stored through a password plugin, either QtKeychain
  (`src/Plugins/QtKeyChain`) or a cleartext fallback
  (`src/Plugins/ClearTextPassword`). New profiles default to QtKeychain;
  profiles that already have saved cleartext passwords keep cleartext. See
  [Caveats: security and data protection](../CAVEATS.md#security-and-data-protection).
  An optional [pass](https://www.passwordstore.org/) (password-store) plugin
  is planned in
  [#533](https://github.com/mikepadiernos/plasma-impresario/issues/533); see
  [Password store](../integrations/kde-plasma.md#password-store).
- **Remote content and links:** remote content in a message stays blocked until
  the user chooses **Load Remote Content**. The reader's link menu shows the
  full target and any reasons for caution before **Open Link**, and
  `MailSafetyPrompt` asks before risky actions.
- **Scanning and junk:** **Open** can first scan an attachment with the local
  ClamAV daemon (`ClamdScanner`), and **Mark as Junk** can move mail to the
  Junk folder. Both are off by default (`MailSafetySettings`). The message
  list offers **Mark as Junk** (<kbd>J</kbd>) and **Mark as Not junk**
  (<kbd>Shift</kbd>+<kbd>J</kbd>).

Nothing has been checked in a real Plasma session; that is
[M14: Real Plasma session verification](../ROADMAP.md#m14-real-plasma-session-verification)
([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319),
![Defined][defined]).

## Refinements

Every issue below is open and in the board's Backlog.

| Refinement                                                                                                                                                                 | Issue                                                                 |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------- |
| Refine credential handling, remote-content controls, attachment safety, ClamAV and spam feedback, and privacy settings                                                     | [#181](https://github.com/mikepadiernos/plasma-impresario/issues/181) |
| Use secure credential storage and explain authentication, certificate, and account-access errors                                                                           | [#182](https://github.com/mikepadiernos/plasma-impresario/issues/182) |
| Offer [pass (password-store)](../integrations/kde-plasma.md#password-store) as an optional password plugin alongside QtKeychain; QtKeychain with KWallet stays the default | [#533](https://github.com/mikepadiernos/plasma-impresario/issues/533) |
| Keep remote content blocked or user-controlled and make external-link destinations visible before opening                                                                  | [#183](https://github.com/mikepadiernos/plasma-impresario/issues/183) |
| Distinguish clean, suspicious, unscanned, and failed scan states without treating unavailable scanning as success                                                          | [#184](https://github.com/mikepadiernos/plasma-impresario/issues/184) |
| Provide understandable spam controls and recovery from misclassification without exposing mail content unnecessarily                                                       | [#185](https://github.com/mikepadiernos/plasma-impresario/issues/185) |
| Test untrusted message content, attachment names, links, and imported data across validation, permissions, and error boundaries                                            | [#186](https://github.com/mikepadiernos/plasma-impresario/issues/186) |
| Check that settings, logs, temporary files, and backups do not inadvertently expose credentials or message contents                                                        | [#187](https://github.com/mikepadiernos/plasma-impresario/issues/187) |

## Related caveats and issues

A dash marks a caveat without its own issue.

| Caveat                                                                                     | Issue                                                                 | Board               |
| ------------------------------------------------------------------------------------------ | --------------------------------------------------------------------- | ------------------- |
| [Security and data protection](../CAVEATS.md#security-and-data-protection)                 | —                                                                     | —                   |
| [Junk and attachment safety](../CAVEATS.md#junk-and-attachment-safety)                     | [#474](https://github.com/mikepadiernos/plasma-impresario/issues/474) | ![Backlog][backlog] |
| [Reading privacy](../CAVEATS.md#reading-privacy)                                           | [#443](https://github.com/mikepadiernos/plasma-impresario/issues/443) | ![Backlog][backlog] |
| [Message security](../CAVEATS.md#message-security)                                         | [#442](https://github.com/mikepadiernos/plasma-impresario/issues/442) | ![Backlog][backlog] |
| [Local data and opened attachments](../CAVEATS.md#local-data-and-opened-attachments)       | [#458](https://github.com/mikepadiernos/plasma-impresario/issues/458) | ![Backlog][backlog] |
| [External services and outbound calls](../CAVEATS.md#external-services-and-outbound-calls) | [#475](https://github.com/mikepadiernos/plasma-impresario/issues/475) | ![Backlog][backlog] |

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[defined]: https://img.shields.io/badge/Defined-57606a
