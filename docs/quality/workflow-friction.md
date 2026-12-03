# Workflow friction review

**[Documentation hub](../README.md)** · **[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Cross-product quality](../refinements/00-cross-product-quality.md)** ·
**[Workflow inventory](workflow-inventory.md)** ·
**[End-to-end coverage](e2e-coverage.md)** · **[Pending tasks](../TODO.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

This page reviews the everyday mail workflows end to end and ranks the
friction that remains
([#16](https://github.com/mikepadiernos/plasma-impresario/issues/16)). It
builds on the [workflow inventory](workflow-inventory.md), which lists every
entry point, and asks a narrower question: for each frequent task, how many
ways are there to start it, can it be done from the keyboard, and can it be
taken back? Comparing these workflows with the
[inspiration principles](../philosophy/inspirations.md) is a separate review,
[#142](https://github.com/mikepadiernos/plasma-impresario/issues/142).
Recorded on 2026-12-01 on `feature/m13-refinements`.

![Issue #16: Completed](https://img.shields.io/badge/%2316-Completed-1a7f37)
![Fixed: 3](https://img.shields.io/badge/Fixed-3-1a7f37)
![Open: 6](https://img.shields.io/badge/Open-6-bf8700)
![Plasma session: M14](https://img.shields.io/badge/Plasma_session-M14-6e7781)

Legend: ![P1][p1] blocks a frequent task, or makes a mistake hard to take
back · ![P2][p2] slows a frequent task or acts on the wrong message ·
![P3][p3] discoverability, or a less frequent task ·
![Fixed][fixed] fixed in this review, or in [#20](https://github.com/mikepadiernos/plasma-impresario/issues/20) for **Open message in New Window…**

> [!NOTE]
>
> The review was done against the code, the menu and toolbar specifications
> and the offscreen and live tests, with plain Qt in the development
> container. Spacing, Breeze styling and real desktop behavior wait for the
> [Plasma session checks in M14](../ROADMAP.md#m14-real-plasma-session-verification).
> No feature is ranked as missing only because another mail client has it.

## Contents

- [Frequent tasks](#frequent-tasks)
- [Findings](#findings)
- [Fixed in this review](#fixed-in-this-review)
- [What was checked](#what-was-checked)

## Frequent tasks

Where each frequent task can be started in the main window. **Menu bar**
names the menu that has it, **Main toolbar** is the default **Navigation**
toolbar, **List menu** the message list's context menu, and **Reader bar** the
action bar above an open message. **Recovery** is how the task is taken back.

| Task                   | Menu bar                          | Shortcut                                                     | Main toolbar                    | List menu                                  | Reader bar        | Recovery                                  |
| ---------------------- | --------------------------------- | ------------------------------------------------------------ | ------------------------------- | ------------------------------------------ | ----------------- | ----------------------------------------- |
| Next unread message    | **Mailbox › Next Unread Message** | <kbd>N</kbd>                                                 | No                              | No                                         | No                | Not needed                                |
| Reply                  | **Message**                       | <kbd>Ctrl</kbd>+<kbd>R</kbd>                                 | **Reply** button                | Open message only                          | **Reply**         | Close the composer; the draft can be kept |
| Reply to all           | **Message**                       | <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>Shift</kbd>+<kbd>R</kbd> | **Reply** button menu           | Open message only                          | **Reply** menu    | As Reply                                  |
| Forward                | **Message**                       | <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>F</kbd>                | Yes                             | Open message only                          | Yes               | As Reply                                  |
| Archive                | **Message**                       | <kbd>A</kbd>                                                 | Yes                             | Yes                                        | Yes               | **Undo Move**, with COPYUID               |
| Delete                 | **Message**                       | <kbd>Delete</kbd>                                            | Yes                             | Yes                                        | **Move to Trash** | **Undo Move** after a move to Trash       |
| Move to a folder       | **Message**                       | <kbd>V</kbd>                                                 | Yes                             | **Move To**                                | No                | **Undo Move**, with COPYUID               |
| Flag                   | **Message**                       | <kbd>S</kbd>                                                 | Yes                             | Yes                                        | Yes               | Toggle again                              |
| Mark as read or unread | **Message**                       | <kbd>M</kbd>, <kbd>Shift</kbd>+<kbd>M</kbd>                  | Read toggle                     | Yes                                        | Read toggle       | Toggle again                              |
| Search the folder      | **Mailbox › Find…**               | <kbd>Ctrl</kbd>+<kbd>F</kbd>                                 | No; quick search above the list | No                                         | No                | **Clear Search and Filters**              |
| Open in a window       | **Message**                       | <kbd>Ctrl</kbd>+<kbd>Return</kbd>                            | No                              | Yes; also **Open in New Tab** with tabs on | No                | Close the window                          |
| Print                  | No                                | No                                                           | No                              | No                                         | No                | Not available                             |

## Findings

| Priority                  | Finding                                                                                                                                                                                                                 | Next step                                                                                                                                                                                                           |
| ------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| ![Fixed][fixed] ![P1][p1] | After Archive, Delete or Move, **Undo** was only a button on the notice above the list, which hides itself after eight seconds unless it has focus. There was no menu item or key for it.                               | **Message › Undo Move**, <kbd>Ctrl</kbd>+<kbd>Z</kbd>; see [below](#fixed-in-this-review)                                                                                                                           |
| ![Fixed][fixed] ![P2][p2] | The message list's context menu offered no reply or forward, although the [menu specification](../refinements/menus/message-list-context-menu.md) plans them.                                                           | Reply by Guess, Reply to All and Forward lead the menu of the open message's row                                                                                                                                    |
| ![P2][p2]                 | Context menus act on the selection or the message in the reader, not on the row that was right-clicked. Reply, Forward, **Add to Calendar…** and **Save as Note** are therefore offered only on the open message's row. | Bind context-menu actions to the clicked rows, [#168](https://github.com/mikepadiernos/plasma-impresario/issues/168)                                                                                                |
| ![P2][p2]                 | **Undo** needs the server's COPYUID (RFC 4315) to know which messages to move back. Without it the notice offers **Open Trash** or **Open Folder** instead, and **Undo Move** stays disabled.                           | A short delay before moves are sent, so that undo does not depend on the server, [#383](https://github.com/mikepadiernos/plasma-impresario/issues/383)                                                              |
| ![P2][p2]                 | Single-message and bulk actions are not equally reachable: the reader bar covers the open message only, and **Move To** is not on it.                                                                                   | Make quick actions consistent across single and bulk selections, [#165](https://github.com/mikepadiernos/plasma-impresario/issues/165)                                                                              |
| ![P3][p3]                 | The menu bar has no **Edit** or **Go** menu, so Undo, Copy and navigation are found through shortcuts, context menus or other menus. The [app menu specification](../refinements/menus/app-menu.md) plans both.         | Menu structure in [#149](https://github.com/mikepadiernos/plasma-impresario/issues/149)                                                                                                                             |
| ![Fixed][fixed] ![P3][p3] | **Open message in New Window…** had no menu item; only <kbd>Ctrl</kbd>+<kbd>Return</kbd> started it.                                                                                                                    | In the **Message** menu and the list menu since [#20](https://github.com/mikepadiernos/plasma-impresario/issues/20); see [below](#fixed-in-this-review)                                                             |
| ![P3][p3]                 | **Reply to All** defaults to four keys, <kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>Shift</kbd>+<kbd>R</kbd>; <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>R</kbd> is **Reply to All but Me**, which is usually what is wanted.        | Keep the defaults, as they are shared with saved keymaps; the shortcut can be changed in **Configure Shortcuts**                                                                                                    |
| ![P3][p3]                 | Printing, **Add contact**, and copying the sender's address, subject or message ID from the list are not implemented.                                                                                                   | Recorded as planned in the [menu specification](../refinements/menus/message-list-context-menu.md#single-message); the per-row entries follow [#168](https://github.com/mikepadiernos/plasma-impresario/issues/168) |

Two layout findings from the [desktop scenarios](e2e-coverage.md#found-while-running-the-scenarios),
a horizontal scroll bar in the reader and the window returning to its earlier
size when the first message opens, are in [EDGE](../EDGE.md#interface-and-embedded-panels)
and need a Plasma session to confirm.

## Fixed in this review

- **Undo Move.** `MainWindow` has an **Undo Move** action in the **Message**
  menu with the standard Undo key, <kbd>Ctrl</kbd>+<kbd>Z</kbd>. It presses the
  notice's **Undo** button, so it moves back exactly what the button would, and
  is enabled only while the notice offers it. A text field with focus, such as
  the quick search, keeps <kbd>Ctrl</kbd>+<kbd>Z</kbd> for its own editing.
  `InlineNotificationBar` reports when its buttons change and can press one by
  name.
- **Reply and forward from the list.** On the row of the message open in the
  reader, the context menu starts with Reply by Guess, Reply to All and
  Forward. They act on the reader's message, so other rows do not offer them
  until [#168](https://github.com/mikepadiernos/plasma-impresario/issues/168).
- **Open message in New Window.** Fixed in
  [#20](https://github.com/mikepadiernos/plasma-impresario/issues/20). **Open message in New Window…**
  (<kbd>Ctrl</kbd>+<kbd>Return</kbd>) is in the **Message** menu after
  **Edit Draft…**, and in the list menu after **Open in New Tab**. It is
  enabled while the list's current row is a message, and the shortcut still
  acts only while the list has focus. Builds without a web engine hide it.

## What was checked

| Check                                                     | What it shows                                                                                                                                                  | Result        |
| --------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------- |
| `test_InlineNotificationBar::actionsCanBeTriggeredByName` | Buttons can be found and pressed by name, and every change is reported                                                                                         | ![Pass][pass] |
| `test_MainWindowAccounts::undoMoveFromTheKeyboard`        | One action answers <kbd>Ctrl</kbd>+<kbd>Z</kbd>; it is in a menu, follows the notice, presses Undo, and leaves text fields alone                               | ![Pass][pass] |
| `test_LiveImapOperations::destructiveActions`             | Against Dovecot, **Undo Move** moves a message back from Trash                                                                                                 | ![Pass][pass] |
| `test_LiveImapPanels::panelsFollowLiveMessages`           | Against Dovecot, the open message's row menu starts with Reply by Guess, Reply to All and Forward, and **Open message in New Window…** opens the row's message | ![Pass][pass] |
| `test_MainWindowAccounts::openMessageWindowFromTheMenu`   | The action is in the **Message** menu, follows the list's current row, and opens one message window                                                            | ![Pass][pass] |
| `test_WorkflowInventory`                                  | **Message › Undo Move** and **Message › Open message in New Window…** have rows in the [inventory](workflow-inventory.md)                                      | ![Pass][pass] |

[p1]: https://img.shields.io/badge/P1-cf222e
[p2]: https://img.shields.io/badge/P2-bf8700
[p3]: https://img.shields.io/badge/P3-6e7781
[fixed]: https://img.shields.io/badge/Fixed-1a7f37
[pass]: https://img.shields.io/badge/Pass-1a7f37
