# Combined integration validation

**[Documentation hub](../README.md)** · **[Roadmap](../ROADMAP.md)** ·
**[Integrations](../integrations/README.md)** ·
**[End-to-end coverage](e2e-coverage.md)** · **[Pending tasks](../TODO.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

This page records the [M13](../ROADMAP.md#m13-refinements) check of every
integration that can be tried without a Plasma session
([#19](https://github.com/mikepadiernos/plasma-impresario/issues/19)): mail
providers, Nextcloud, desktop handoffs and Plasma Opus, run together against
one build. It lists what ran, where, and what remains for
[M14](../ROADMAP.md#m14-real-plasma-session-verification). Counts are test
slots, one per test function, as in the
[acceptance map](../refinements/acceptance.md#latest-results). Recorded on
2026-12-01 at `c76ebe67` on `feature/m13-refinements`.

![Issue #19: Completed](https://img.shields.io/badge/%2319-Completed-2da44e)
![Live slots: 23 of 23 pass](https://img.shields.io/badge/Live_slots-23%2F23_pass-1a7f37)
![Desktop scenarios: 10 of 10 pass](https://img.shields.io/badge/Desktop_scenarios-10%2F10_pass-1a7f37)
![Plasma Opus exchange: 8 of 8 pass](https://img.shields.io/badge/Plasma_Opus_exchange-8%2F8_pass-1a7f37)
![Plasma session: M14](https://img.shields.io/badge/Plasma_session-M14-6e7781)

Legend: ![Pass][pass] passes · ![Not covered][not-covered] needs a Plasma
session, a real provider or a real account; see
[what remains](#what-remains-for-m14)

> [!NOTE]
>
> Everything here runs in the headless Linux development container against
> loopback-only servers with synthetic users, mail and files, or against a
> `git archive` copy of Plasma Opus's code. No real account, provider, Plasma
> session or Plasma Opus configuration is touched.

## Contents

- [Results](#results)
- [Plasma Opus](#plasma-opus)
- [Running the checks](#running-the-checks)
- [What remains for M14](#what-remains-for-m14)

## Results

| Integration                     | Check                                                                                                              | Environment                                  | Result                           |
| ------------------------------- | ------------------------------------------------------------------------------------------------------------------ | -------------------------------------------- | -------------------------------- |
| IMAP, panels                    | `test_LiveImapPanels`: details, contact, related messages and attachments follow live messages                     | Dovecot, offscreen                           | ![Pass][pass] 1 of 1             |
| POP3                            | `test_LivePop3`: TLS and STARTTLS downloads, removal after download, untrusted certificates and wrong passwords    | Dovecot, offscreen                           | ![Pass][pass] 5 of 5             |
| JMAP                            | `test_LiveJmap`: special folders, changes both ways, incremental sync, sending and wrong passwords                 | Stalwart `v0.11.8`, offscreen                | ![Pass][pass] 6 of 6             |
| Nextcloud                       | `test_LiveNextcloud`: app passwords, permissions, saving attachments, shares, full storage and unreachable servers | Nextcloud, offscreen                         | ![Pass][pass] 11 of 11           |
| Desktop handoffs                | `integrations` scenario: `--attach` with a `mailto:`, `--message-id` after **Search Servers**, `--nextcloud-share` | Installed app on Xvfb and Openbox, AT-SPI    | ![Pass][pass]                    |
| Desktop, tray and notifications | The other nine [desktop scenarios](e2e-coverage.md#scenarios)                                                      | Installed app on Xvfb and Openbox, stand-ins | ![Pass][pass] 9 of 9             |
| Plasma Opus themes and keymaps  | `test_PlasmaOpusInterop` against Plasma Opus's own `ThemeProfiles` and `KeymapFile`                                | Plasma Opus `dc34d2e`, offscreen             | ![Pass][pass] 8 of 8, three runs |

`live-jmap.sh` pins Stalwart `v0.11.8`, the default of `STALWART_IMAGE`; the
`latest` image, version 1.2, does not work with the test's configuration.

## Plasma Opus

The exchange builds Plasma Opus's profile and keymap readers and writers from
its `origin/main` and passes files both ways. Theme profiles and keyboard
settings survive the round trip, and both apps accept, warn about or refuse the
same malformed files. The one difference in shared defaults, striped rows, is
deliberate; see the
[shared design system](../integrations/plasma-opus-design-system.md#deliberate-exceptions).

## Running the checks

Each script prints the test output and leaves the servers' state in the build
directory. Run them from the host with a configured build directory:

```sh
tools/dev-container/run.sh sh tools/dev-container/live-imap-panels.sh build-container
tools/dev-container/run.sh sh tools/dev-container/live-pop3.sh build-container
tools/dev-container/live-jmap.sh build-container
tools/dev-container/live-nextcloud.sh build-container
tools/dev-container/run.sh sh tools/dev-container/e2e-scenarios.sh build-container integrations
tools/dev-container/plasma-opus-interop.sh build-container ../plasma-opus origin/main
```

## What remains for M14

| Integration    | Not covered here                                                                                                 |
| -------------- | ---------------------------------------------------------------------------------------------------------------- |
| Plasma session | Breeze, KWin, the real notification server and tray host, Plasma Activities, session end and restore             |
| KWallet        | Storing, reading and migrating passwords in a real wallet                                                        |
| Mail providers | Gmail, Outlook.com and Microsoft 365 with OAuth; Microsoft stays [blocked](../integrations/microsoft.md)         |
| Nextcloud      | Hosted providers and accounts added through KDE Online Accounts                                                  |
| Plasma Opus    | A running Plasma Opus importing, following and handing over files, links and profiles                            |
| Files          | **Show in Folder** through `org.freedesktop.FileManager1`, the XDG portal file chooser, and sharing from Dolphin |

[pass]: https://img.shields.io/badge/Pass-1a7f37
[not-covered]: https://img.shields.io/badge/Not_covered-6e7781
