# Accessibility and keyboard audit

**[Documentation hub](../README.md)** · **[Roadmap](../ROADMAP.md)** ·
**[Release readiness](../RELEASE.md)** · **[Pending tasks](../TODO.md)** ·
**[Caveats](../CAVEATS.md)** · **[End-to-end coverage](e2e-coverage.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

This page records the [M11](../ROADMAP.md#m11-release-readiness-and-polish)
audit of accessible names, keyboard-only use, localization and scaled displays
([#53](https://github.com/mikepadiernos/plasma-impresario/issues/53),
[#135](https://github.com/mikepadiernos/plasma-impresario/issues/135)). It
lists what was checked and how, and the result recorded on 2026-11-28. The
[M13](../ROADMAP.md#m13-refinements) consistency work
([#17](https://github.com/mikepadiernos/plasma-impresario/issues/17)) extended
it on 2026-12-01 to shortcuts of disabled actions, account settings of every
protocol, and the reader and panels filled with live mail.

![Issues #53 and #135: Merged](https://img.shields.io/badge/%2353_%23135-Merged-8250df)
![Issue #17: Completed](https://img.shields.io/badge/%2317-Completed-2da44e)
![Audit: 2026-12-01](https://img.shields.io/badge/Audit-2026--12--01-0969da)
![Plasma session: M14](https://img.shields.io/badge/Plasma_session-M14-6e7781)

Legend: ![Pass][pass] passes · ![Fixed][fixed] found and fixed during the
audit · ![Limitation][limitation] known gap · ![Not covered][not-covered]
outside this audit, see the notes

> [!NOTE]
>
> Every check here runs offscreen in the headless Linux development container
> through Qt's accessibility interfaces, which are what AT-SPI exposes to Orca.
> Nothing on this page was heard through a screen reader or seen in a Plasma
> session; see [what the audit does not cover](#what-the-audit-does-not-cover).

## Contents

- [Result](#result)
- [What was checked](#what-was-checked)
- [Found and fixed](#found-and-fixed)
- [How to run](#how-to-run)
- [What the audit does not cover](#what-the-audit-does-not-cover)

## Result

Recorded on 2026-11-28 and extended on 2026-12-01.

| Area                          | Result                      | Evidence                                                                                                                                                                                             |
| ----------------------------- | --------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Names in the main window      | ![Pass][pass]               | `test_AccessibilityAudit::mainWindowControlsHaveNames`                                                                                                                                               |
| Names in dialogs              | ![Fixed][fixed]             | `test_AccessibilityAudit::dialogControlsHaveNames`, 17 windows, including account settings for IMAP, POP3 and JMAP                                                                                   |
| Names with live mail          | ![Fixed][fixed]             | `test_LiveImapPanels`, the reader and every panel filled from the synthetic Dovecot server, and the connected account's settings                                                                     |
| Unambiguous shortcuts         | ![Pass][pass]               | `test_AccessibilityAudit::shortcutsAreUnambiguous`, 29 shortcuts                                                                                                                                     |
| Shortcuts of disabled actions | ![Pass][pass]               | `test_AccessibilityAudit::shortcutsOfDisabledActionsAreDistinct`, 63 sequences                                                                                                                       |
| Protocol log labels           | ![Fixed][fixed]             | `test_Accessibility::protocolLogShowsSourceLabelsAsText`                                                                                                                                             |
| Tab reaches every control     | ![Pass][pass]               | `test_AccessibilityAudit::tabReachesVisibleControls`                                                                                                                                                 |
| Region cycling and RTL order  | ![Pass][pass]               | `test_MainWindowAccounts::focusCyclesThroughShellRegions`, `focusFollowsScreenOrder`                                                                                                                 |
| Keyboard message headers      | ![Pass][pass]               | `test_Accessibility::expanderIsAKeyboardButton`, `addressLinksTakeTheKeyboard`                                                                                                                       |
| Scaled displays               | ![Pass][pass]               | `test_LayoutReadability`, and the audit at `QT_SCALE_FACTOR` 1.5 and 2                                                                                                                               |
| Localizable strings           | ![Fixed][fixed]             | Source sweep; one literal fixed                                                                                                                                                                      |
| Menu ellipses                 | ![Limitation][limitation]   | Mixed `...` and `…`; see the [accessibility caveat](../CAVEATS.md#accessibility-and-theming) ([#472](https://github.com/mikepadiernos/plasma-impresario/issues/472))                                 |
| Translations                  | ![Limitation][limitation]   | No `.po` catalog for the `plasma-impresario` domain; see the [accessibility caveat](../CAVEATS.md#accessibility-and-theming) ([#472](https://github.com/mikepadiernos/plasma-impresario/issues/472)) |
| Screen reader and Plasma      | ![Not covered][not-covered] | AT-SPI [desktop scenarios](e2e-coverage.md#desktop-scenarios) run on Xvfb; Orca, Breeze High Contrast and fractional scaling wait for [M14](../ROADMAP.md#m14-real-plasma-session-verification)      |

## What was checked

**Accessible names.** The audit walks every visible control (buttons, fields,
combo boxes, lists, trees, spin boxes, sliders and text editors) and asks its
`QAccessibleInterface` for a name, as Orca would through AT-SPI. Scroll bars,
headers and the inner parts of spin boxes, fields and combo boxes are skipped
because the screen reader announces them through their owner. It covers:

- the main window as it opens, offline, with no account;
- every page of **Settings** and every tab inside those pages;
- **Account Settings** for an IMAP, a POP3 and a JMAP account, each showing its
  own server page. A POP3 or JMAP account gets a profile of its own, because it
  goes online as it starts and may ask for a password meanwhile;
- **Add Account**, **Offline Search Index**, **Mail Rules**, **Activity**,
  **Configure Notifications**, **Find Saved Files**, **Go to Folder**,
  **Compose**, the shortcut overview, **Configure Shortcuts**, **About**, the
  outbox and the search builder;
- with live mail, in `test_LiveImapPanels`: the window with a message open and
  the details, contact, related-messages and attachments panels filled and
  spread over the left column, the right column and the footer, then the
  settings of that connected account.

The checks shared by both tests live in `tests/Utils/AccessibilityAudit.h`.

**Shortcuts.** Every distinct key sequence of an enabled action or shortcut in
the window is pressed with focus in the message list. Each shortcut event is
recorded and swallowed so that nothing opens. None is ambiguous, and 27 of
the 29 reach an action from the list. <kbd>Esc</kbd> belongs to the reader,
where it returns focus to the list, and
<kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>Backspace</kbd> (**Clear Search and
Filters**) is enabled only while a search or filter narrows the list.

**Shortcuts of disabled actions.** Actions that need an open folder or a
selected message are disabled at startup, so pressing their keys proves
nothing. Instead, every window-wide sequence of every action and shortcut,
enabled or not, is collected; 33 of those actions are disabled at startup. No
two of the 63 sequences belong to different owners.

**Tab order.** Tab is pressed up to 300 times from the message list. Every
visible, enabled control that accepts Tab focus is reached; at startup that
is 12 controls.

**Scaled displays.** The audit passes unchanged at `QT_SCALE_FACTOR` 1.5 and 2.
`test_LayoutReadability` already checks that the wide and compact layouts keep
every pane readable at 800x600, 1366x768 and 2560x1440, with 10 and 16 pt text
and at 200% scale.

**Localization.** A sweep of `src/Gui` for literal strings passed to labels,
buttons, tooltips, titles and placeholders found one user-visible string
outside `i18n()`, `i18nc()` or `tr()`. The rest are object names, icon names and
a style-sheet example.

## Found and fixed

| Window or area      | Controls that had no name                                                                       | Status          |
| ------------------- | ----------------------------------------------------------------------------------------------- | --------------- |
| Settings            | The settings group list and its search field                                                    | ![Fixed][fixed] |
| Settings, Theme     | Accent and role color buttons and their checkboxes, account color buttons and checkboxes        | ![Fixed][fixed] |
| Settings, overrides | Per-account override editors, now named after their setting                                     | ![Fixed][fixed] |
| Settings, other     | Mark-read delay, indexed accounts, notes folders, workspace list, Vim bindings, followed keymap | ![Fixed][fixed] |
| Search index        | The indexed folder list                                                                         | ![Fixed][fixed] |
| Find Saved Files    | The folder list                                                                                 | ![Fixed][fixed] |
| Compose             | Message text, attachment list, each recipient's type and address ("To address", "Cc address")   | ![Fixed][fixed] |
| Configure Shortcuts | The shortcut tree                                                                               | ![Fixed][fixed] |
| Reader placeholder  | Builds without a web engine showed an untranslated English placeholder                          | ![Fixed][fixed] |
| Account Settings    | IMAP idle renewal, refresh interval and account icon; identity list and its move buttons        | ![Fixed][fixed] |
| Account Settings    | Largest attachment to index; Use IMAP Credentials on the Outgoing page                          | ![Fixed][fixed] |
| Reader              | Each attachment's icon button, now named after the file; the action bar's overflow button       | ![Fixed][fixed] |
| Main toolbar        | The overflow button, named **More Actions** like the reader's                                   | ![Fixed][fixed] |
| Protocol log        | Source labels were inserted as HTML; they are now shown as text                                 | ![Fixed][fixed] |

The **Settings**, **Add Account**, **About** and **Configure Shortcuts**
actions also gained object names so that tests can find them.

## How to run

The audit is `test_AccessibilityAudit`. Run it in the
[development container](../../CONTRIBUTING.md), at the default scale and at
`QT_SCALE_FACTOR=2`:

```bash
tools/dev-container/run.sh sh -c 'cmake --build build --target test_AccessibilityAudit && cd build && QT_QPA_PLATFORM=offscreen ./test_AccessibilityAudit'
tools/dev-container/run.sh sh -c 'cd build && QT_SCALE_FACTOR=2 QT_QPA_PLATFORM=offscreen ./test_AccessibilityAudit'
```

The test prints each control without a name, each ambiguous shortcut and each
control Tab cannot reach, with the path of object names leading to it.

The other tests in the [result](#result) table run with the suite:

```bash
cd build && QT_QPA_PLATFORM=offscreen ctest --output-on-failure \
    -R 'test_(AccessibilityAudit|Accessibility|MainWindowAccounts|LayoutReadability)'
```

`test_LayoutReadabilityScaled` repeats `test_LayoutReadability` at a device
pixel ratio of 2.

The audit with live mail is part of the opt-in panels test, which starts a
disposable Dovecot server with synthetic accounts and messages:

```bash
tools/dev-container/run.sh sh tools/dev-container/live-imap-panels.sh build
```

## What the audit does not cover

- ![Not covered][not-covered] What Orca actually says, and in which order. The
  [desktop scenarios](e2e-coverage.md#desktop-scenarios)
  ([#380](https://github.com/mikepadiernos/plasma-impresario/issues/380),
  merged) now drive the installed application through AT-SPI on Xvfb, with
  plain Qt and no screen reader. What remains for
  [M14](../ROADMAP.md#m14-real-plasma-session-verification) is a real Plasma 6
  session: what Orca says, Breeze High Contrast and fractional scaling.
- ![Not covered][not-covered] Pressing the shortcuts of disabled actions in
  the state where they work. Their sequences are checked for clashes instead.
- ![Not covered][not-covered] Windows that open only during live work, such as
  password prompts, certificate warnings and the composer replying to a live
  message.
- ![Limitation][limitation] Menu items mix `...` (49 strings) and `…` (93).
  They are left alone so that existing translations keep matching.
- ![Limitation][limitation] No `.po` catalog exists for the
  `plasma-impresario` translation domain, which `i18n()` and `i18nc()` use.
  `poqm/` holds the `trojita_qt` catalogs inherited from Trojitá for `tr()`
  strings, and `po/` holds only translated handbooks.

Caveat: [Accessibility and theming](../CAVEATS.md#accessibility-and-theming)
([#472](https://github.com/mikepadiernos/plasma-impresario/issues/472)).

[fixed]: https://img.shields.io/badge/Fixed-1a7f37
[limitation]: https://img.shields.io/badge/Limitation-bc4c00
[not-covered]: https://img.shields.io/badge/Not_covered-6e7781
[pass]: https://img.shields.io/badge/Pass-1a7f37
