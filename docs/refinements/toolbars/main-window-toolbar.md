# Navigation toolbar

**[Documentation](../../README.md)** ·
**[Roadmap: M13](../../ROADMAP.md#m13-refinements)** ·
**[Refinements](../README.md)** ·
**[Toolbars](README.md)** ·
**[Menus](../menus/README.md)** ·
**[Interface design](../../philosophy/designs.md)**

This page specifies the proposed Impresario-specific icon toolbar for the
[M13.02 shell and interaction](../01-shell-and-interaction.md) work. It is
separate from the account and folder sidebar. Each entry is mapped to the
**Navigation** toolbar that exists today, checked against `src/Gui/Window.cpp`
on 2026-11-29.

Legend: ![Exists][exists] in the current code on `main`, not checked in a real
Plasma session · ![Planned][planned] not implemented yet

| Roadmap subsection                                                | Issue                                                                 |
| ----------------------------------------------------------------- | --------------------------------------------------------------------- |
| [M13.02: Shell and interaction](../../ROADMAP.md#m13-refinements) | [#151](https://github.com/mikepadiernos/plasma-impresario/issues/151) |

## Purpose

The toolbar holds compose, common message actions and utility entry points. It
can be positioned in any shell region:

- Within either side column it can dock to the top, bottom, left or right edge,
  including vertical placement.
- A full-height placement at the left or right window edge runs the toolbar
  the height of the window, down to the status bar. The status bar moves into
  the shell column in that mode so it does not cut the toolbar short.
- It reserves space rather than covering the header, content or status bar.

Other toolbars remain horizontal.

## Toolbar tree

The pictured left-edge arrangement is one possible placement:

```text
┌─────────────────┐
│ Compose         │
│ Mail actions    │
│ ...             │
│                 │
│ Expanding space │
│                 │
│ Utility actions │
│ Application menu│
└─────────────────┘
```

The diagram shows grouping, not a fixed icon order or a complete action list.
The upper group can include compose and common message actions; the lower group
holds utility and application-menu entry points.

## Actions

Items appear in this order in the current toolbar. Separators follow
**Expunge** and the expanding space.

| Action                            | Shortcut                                      | Availability                                     | Notes                                                                                                                                                                                                                                                                                   |
| --------------------------------- | --------------------------------------------- | ------------------------------------------------ | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Navigate Back                     | <kbd>Alt</kbd>+<kbd>Left</kbd>                | ![Exists][exists] One At a Time layout only      | Inserted at the start of the toolbar; the shortcut is the platform Back key                                                                                                                                                                                                             |
| New Message                       | <kbd>Ctrl</kbd>+<kbd>N</kbd>                  | ![Exists][exists] Always                         | Its menu adds **Edit Draft…**                                                                                                                                                                                                                                                           |
| Reply                             | —                                             | ![Exists][exists] Online, with a message shown   | Default follows the message: Reply to Mailing List, else Reply to All but Me, else Private Reply; the menu lists all four                                                                                                                                                               |
| Forward                           | <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>F</kbd> | ![Exists][exists] Online, with a message shown   | Forwards as an attachment                                                                                                                                                                                                                                                               |
| Expunge                           | <kbd>Ctrl</kbd>+<kbd>E</kbd>                  | ![Exists][exists] Online                         | Removes messages marked as deleted                                                                                                                                                                                                                                                      |
| Mark as Read                      | <kbd>M</kbd>                                  | ![Exists][exists] Online, with messages selected | Toggle                                                                                                                                                                                                                                                                                  |
| Mark as Deleted                   | <kbd>Delete</kbd>                             | ![Exists][exists] Online, with messages selected | Toggle                                                                                                                                                                                                                                                                                  |
| Mark as Flagged                   | <kbd>S</kbd>                                  | ![Exists][exists] Online, with messages selected | Toggle                                                                                                                                                                                                                                                                                  |
| Mark as Junk                      | <kbd>J</kbd>                                  | ![Exists][exists] Online, with messages selected | Toggle                                                                                                                                                                                                                                                                                  |
| Mark as Not junk                  | <kbd>Shift</kbd>+<kbd>J</kbd>                 | ![Exists][exists] Online, with messages selected | Toggle                                                                                                                                                                                                                                                                                  |
| Archive                           | <kbd>A</kbd>                                  | ![Exists][exists] Online, with messages selected | Moves to the account's archive folder, `Archive` unless configured; disabled when every selected message is already there                                                                                                                                                               |
| Move to Folder                    | <kbd>V</kbd>                                  | ![Exists][exists] Online, with messages selected | **Move to Folder…** opens a folder picker; the menu lists recent **Move To** folders                                                                                                                                                                                                    |
| Expanding space                   | —                                             | ![Exists][exists] Always                         | Separates mail actions from the indicators                                                                                                                                                                                                                                              |
| Activity indicator                | —                                             | ![Exists][exists] Always                         | Spinner while IMAP tasks run; the tooltip counts ongoing actions                                                                                                                                                                                                                        |
| Network indicator                 | —                                             | ![Exists][exists] Always                         | Opens the **Network Access** menu                                                                                                                                                                                                                                                       |
| Main menu button                  | —                                             | ![Exists][exists] While the menu bar is hidden   | Opens the Application, View, Mailbox, Message and Help menus and **Show Main Menu Bar**                                                                                                                                                                                                 |
| Menu corner markers               | —                                             | ![Exists][exists] Always                         | New Message, Reply, Move to Folder, the network indicator and the main menu button show a corner marker instead of an arrow; added in [M09](../../ROADMAP.md#m09-themes-and-branding-foundation)                                                                                        |
| Corner markers in every placement | —                                             | ![Partial][partial]                              | Checked offscreen in all navigation placements; side columns show only New Message and Reply at the default width, and right-to-left is unit-tested only. Refined in [M13.02](../../ROADMAP.md#m13-refinements) ([#486](https://github.com/mikepadiernos/plasma-impresario/issues/486)) |
| Customization mode                | —                                             | ![Planned][planned]                              | See [toolbars and customization](../../philosophy/designs.md#toolbars-and-customization)                                                                                                                                                                                                |
| Full-height placement             | —                                             | ![Exists][exists] Left or right edge             | Runs the full window height, down to the status bar; offscreen tests only, real-session check pending in [M14](../../ROADMAP.md#m14-real-plasma-session-verification)                                                                                                                   |
| Side-column docking               | —                                             | ![Planned][planned]                              | Docking inside a side column                                                                                                                                                                                                                                                            |

> [!NOTE]
>
> The availability column follows the enable rules in `src/Gui/Window.cpp`;
> "Online" means the network access policy is not **Offline**. **Archive** and
> **Move to Folder** also need an account whose server can move messages, and
> **Mark as Junk** and **Mark as Not junk** need server-side flags.

## Current toolbar

The toolbar exists today as the Qt toolbar titled **Navigation**, built in
`src/Gui/Window.cpp`. It docks at the left window edge by default, can be moved
to another edge, and restores its position with the window state. **View › Show
Toolbar** hides or shows it. The account selector that used to sit at its start
is hidden; switching accounts uses the folder sidebar or
<kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>PgDown</kbd> and
<kbd>Ctrl</kbd>+<kbd>Alt</kbd>+<kbd>PgUp</kbd>.

The **Navigation Toolbar Position** submenu of **View** also offers
**Full height, left** and **Full height, right**. Those placements run the
toolbar the full window height; the status bar moves into the shell column
while they are active.

Compared with this specification, the current toolbar has no customization
mode and cannot dock inside a side column. Its menu buttons use corner markers
in every navigation placement. An offscreen test checks that each visible marked
button draws its marker in the lower trailing corner
(`navigationToolbarMenuMarkersInEveryPlacement`). At the default column width
(256 px against a 476 px horizontal size hint at a 1400 px window), side-column
placements show only New Message and Reply. The other marked buttons move into
the overflow menu. This is the accepted behavior for the horizontal toolbar;
a vertical orientation or a wider column is a layout decision for
[#151](https://github.com/mikepadiernos/plasma-impresario/issues/151). Whether
overflowed menu buttons keep their menus is not yet checked. Right-to-left
mirroring is covered by a unit test only, not by a placement test. Refinements
are tracked in [#486](https://github.com/mikepadiernos/plasma-impresario/issues/486).

## Design rules

- Use compact theme icons, visible focus, accessible names and tooltips. Clearly
  distinguish unavailable actions from active ones.
- Indicate icons that open menus with a small accent-colored corner on the icon
  instead of a caret, as introduced in
  [M09](../../ROADMAP.md#m09-themes-and-branding-foundation) and refined in
  [#486](https://github.com/mikepadiernos/plasma-impresario/issues/486). The
  corner sits in the lower trailing corner, mirrors for right-to-left layouts
  and keeps its place in vertical placements. It means "has a menu", not
  selection. Preserve keyboard access to those menus.
- Take padding and spacing from the shared spacing scale, kept in step with
  Plasma Opus
  ([#487](https://github.com/mikepadiernos/plasma-impresario/issues/487)).
- Keep actions scoped to the active account, folder, message or pane; update
  availability when context changes. Make destructive actions recognizable and
  confirm them where appropriate.
- Use an expanding spacer to separate the mail and utility groups, adapting
  their arrangement to the toolbar orientation. Keep actions reachable through
  accessible overflow when the window is too small.
- Preserve the toolbar's contents and placement across sessions and allow
  customization through the shared mode. The toolbar remains usable when sidebar
  panels or message panes are hidden.

> [!NOTE]
>
> The exact action set, spacing and visual treatment require validation with
> representative mail workflows and Plasma themes.

[exists]: https://img.shields.io/badge/Exists-1a7f37
[partial]: https://img.shields.io/badge/Partial-9a6700
[planned]: https://img.shields.io/badge/Planned-6e7781
