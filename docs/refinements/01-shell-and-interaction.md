# Shell and interaction refinement

**[Documentation](../README.md)** ·
**[Roadmap: M13](../ROADMAP.md#m13-refinements)** ·
**[Refinements](README.md)** ·
**[Previous: Cross-product quality](00-cross-product-quality.md)** ·
**[Next: Accounts, sync, and storage](02-accounts-sync-and-storage.md)** ·
**[Menus](menus/README.md)** ·
**[Toolbars](toolbars/README.md)**

This page is the source of truth for the M13.02 plan: its goal, acceptance
criteria and current baseline. The [roadmap](../ROADMAP.md#m13-refinements)
owns the item list and the
[project board](https://github.com/users/mikepadiernos/projects/4) owns status;
statuses are as of 2026-11-29.

Legend: ![Backlog][backlog] on the project board, not started ·
![Merged][merged] merged into `main`

| Roadmap subsection                                             | Parent issue                                                        | Board               | Items         |
| -------------------------------------------------------------- | ------------------------------------------------------------------- | ------------------- | ------------- |
| [M13.02: Shell and interaction](../ROADMAP.md#m13-refinements) | [#21](https://github.com/mikepadiernos/plasma-impresario/issues/21) | ![Backlog][backlog] | 13, none done |

## Goal

Refine navigation, panes, layouts, toolbars, density and keyboard flow so that
the shell stays clear, stable and keyboard-friendly in every layout, and stays
consistent with Plasma Opus where the two apps overlap.

## Acceptance criteria

- The app remains understandable in compact, comfortable, and focus modes.
- Keyboard users can navigate the shell without visual ambiguity.
- Layout changes remain stable and restore cleanly after restart or reconnect.
- Menus and toolbar actions remain synchronized with the current account,
  folder, and selection.

## Current baseline

No M13.02 work has started. The shell it refines:

- **Shell and layouts:** the mail shell, the Compact, Wide and One At a Time
  layouts, embedded panels and <kbd>F6</kbd>/<kbd>Shift</kbd>+<kbd>F6</kbd>
  focus cycling were built in M02. See
  [Current interface](../philosophy/designs.md#current-interface).
- **Header:** the optional **View › Show Header** strip is a simple shell
  header, off by default. It is not the designed header planned in
  [#306](https://github.com/mikepadiernos/plasma-impresario/issues/306).
- **Menus and toolbars:** the [menu](menus/README.md) and
  [toolbar](toolbars/README.md) specifications record which actions exist
  today and which are planned.
- **Appearance:** the M09 foundations that #486 and #487 refine are merged;
  see [Recommendations for overlapping items](#recommendations-for-overlapping-items).

Offscreen tests and live IMAP tests against a synthetic Dovecot server cover
the shell. Nothing has been checked in a real Plasma session; that is
[M14: Real Plasma session verification](../ROADMAP.md#m14-real-plasma-session-verification)
([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319),
![Defined][defined]).

## Refinements

Every issue below is open; the board shows how far each one is. A dash
marks a refinement recorded only in this plan, not on the roadmap.

| Refinement                                                                                                                                                                     | Issue                                                                 |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | --------------------------------------------------------------------- |
| Refine navigation, panes, toolbars, layouts, density, focus states, and keyboard interaction                                                                                   | [#149](https://github.com/mikepadiernos/plasma-impresario/issues/149) |
| Validate the [five-region shell](../philosophy/designs.md#panes-and-placement): side-column navigation, stacked or side-by-side main content, and configurable embedded panels | —                                                                     |
| Preserve pane sizes, visibility, and focus across restarts and layout changes                                                                                                  | [#150](https://github.com/mikepadiernos/plasma-impresario/issues/150) |
| Make primary actions discoverable without crowding compact layouts; allow toolbar customization                                                                                | [#151](https://github.com/mikepadiernos/plasma-impresario/issues/151) |
| Build the designed header with search, compose, the account switcher, and connection status                                                                                    | [#306](https://github.com/mikepadiernos/plasma-impresario/issues/306) |
| Add sliding and floating panel placements, and rearrange panels in the customization mode                                                                                      | [#307](https://github.com/mikepadiernos/plasma-impresario/issues/307) |
| Mark icon menus on the main side toolbar with an accent-colored corner instead of carets, in every placement                                                                   | [#486](https://github.com/mikepadiernos/plasma-impresario/issues/486) |
| Keep spacing and theme in sync with Plasma Opus, falling back to Plasma without it                                                                                             | [#487](https://github.com/mikepadiernos/plasma-impresario/issues/487) |
| Draw the folder sidebar's accordion headers like Plasma Opus section titles, with the icon before the title and the caret at the trailing edge                                 | [#562](https://github.com/mikepadiernos/plasma-impresario/issues/562) |
| Verify keyboard-only navigation, visible focus, and predictable focus restoration after dialogs and actions                                                                    | [#152](https://github.com/mikepadiernos/plasma-impresario/issues/152) |
| Validate compact, comfortable, and focus modes at narrow window sizes and different display scales                                                                             | [#153](https://github.com/mikepadiernos/plasma-impresario/issues/153) |
| Keep menu and toolbar actions synchronized with the active account, folder, and selection, including while views refresh                                                       | [#154](https://github.com/mikepadiernos/plasma-impresario/issues/154) |
| Preserve customized menus, toolbars, shortcuts, and saved layouts when defaults change or actions are added                                                                    | [#155](https://github.com/mikepadiernos/plasma-impresario/issues/155) |
| Restore windows to a usable visible position after display changes without overriding window-manager placement                                                                 | [#156](https://github.com/mikepadiernos/plasma-impresario/issues/156) |
| Keep controls usable with long translations, right-to-left layouts, and reduced-motion preferences                                                                             | [#157](https://github.com/mikepadiernos/plasma-impresario/issues/157) |

The Focus layout for #149 is covered by two offscreen tests in `test_MainWindowShell`. How keyboard focus reaches folders in Focus is an open decision, recorded in the [M13.02 handoff](../TODO.md#m1302-shell-and-interaction).

## Recommendations for overlapping items

These recommendations were written on 2026-11-27, before M09 merged, to shape
the M09 work so that M13 tunes it instead of redoing it. They are kept as a
dated record. M09 is now ![Merged][merged], and the following exist:

- **Corner markers:** `AppearanceStyle::addMenuMarker` draws the corner. A
  click runs the default action; a press and hold, a right click or
  <kbd>Alt</kbd>+<kbd>Down</kbd> opens the menu. It is applied to the compose,
  reply, move, network-indicator and main-menu buttons on the
  **Navigation** toolbar and to the reader bar's reply button.
- **Spacing and appearance:** `SpacingScale` (50 to 200), `CornerRadius` and
  `AccentColor` settings in `src/UiUtils/Theme.cpp`.
- **Theme profiles:** `src/UiUtils/ThemeProfiles.cpp` reads the
  `plasma-impresario-theme` and `plasma-opus-theme` version 1 formats, limited
  to 512 KiB, 100 profiles and 100-character names. **Follow Plasma Opus File…** and
  **Stop Following** are in the appearance settings (`ThemeGroup`).

The remaining recommendations are proposals for #486 and #487, not implemented
behavior.

| M09 foundation                                                                                                                                                  | M13.02 refinement                                                     | Shared concern                          |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------- | --------------------------------------- |
| Shell styling and corner markers ([#123](https://github.com/mikepadiernos/plasma-impresario/issues/123))                                                        | [#486](https://github.com/mikepadiernos/plasma-impresario/issues/486) | How icon menus are marked and opened    |
| Text and spacing ([#290](https://github.com/mikepadiernos/plasma-impresario/issues/290), [#292](https://github.com/mikepadiernos/plasma-impresario/issues/292)) | [#487](https://github.com/mikepadiernos/plasma-impresario/issues/487) | One spacing scale matching Plasma Opus  |
| Theme sharing with Plasma Opus ([#268](https://github.com/mikepadiernos/plasma-impresario/issues/268))                                                          | [#487](https://github.com/mikepadiernos/plasma-impresario/issues/487) | One profile format and how to follow it |

### Icon menu corners

- **Draw it in one place.** Put the marker in an app-local proxy style, the
  same one that will scale spacing, rather than in each button. Plasma Opus
  uses this design (`AppearanceStyle`, a `QProxyStyle` installed only when an
  option differs from the widget style). Every menu button then changes at
  once, and M13 only adjusts placement.
- **Decide the interaction once, in M09.** A click runs the default action;
  a press and hold, a right click, <kbd>Alt</kbd>+<kbd>Down</kbd> or the
  <kbd>Menu</kbd> key opens the menu. Buttons without a default action, such as
  the main menu and the network indicator, open the menu on click and still
  show the corner. This replaces the split `MenuButtonPopup` arrows used before
  M09.
- **Use one convention across the app.** Apply the corner to every icon-only
  menu button, including the reader bar's reply, the attachment icon and the
  composer's buttons, not only the side toolbar. #486 then covers the side
  toolbar's placements and right-to-left layouts.
- **Size and contrast.** Size the triangle from the icon, about a quarter of
  its edge and at least 4 logical pixels. Give it a one-pixel edge in the
  window background color so it stays visible on accent-colored hover and
  checked states. Use the text color in high-contrast schemes.
- **Say it, not only show it.** Add "Has a menu" to the accessible
  description and mention the menu shortcut in the tooltip.
- **Test the pixels.** Render buttons offscreen to an image and check the
  corner's color and position for each placement, direction and scale.

### Spacing

- **One setting, not two.** M09.07 plans both named spacing options (compact,
  normal, comfortable, custom) and a global scale. Make them one percent scale
  from 50 to 200, Plasma Opus's range, with named presets as shortcuts (for
  example Compact 75, Normal 100, Comfortable 125). #487 then copies a single
  value.
- **Keep row density separate.** The M02 message-list density
  ([#75](https://github.com/mikepadiernos/plasma-impresario/issues/75))
  stays its own choice, as Plasma Opus keeps item density apart from its
  spacing scale.
- **Scale the same metrics as Plasma Opus.** Scale the layout margins and
  spacing, toolbar item spacing and margins, tab padding and dock title
  margins (`PM_Layout*`, `PM_ToolBarItemSpacing`, `PM_ToolBarItemMargin`,
  `PM_TabBarTabHSpace`, `PM_TabBarTabVSpace`, `PM_DockWidgetTitleMargin`).
  Apply them only to the main window and leave dialogs at Plasma's spacing, as
  Plasma Opus does. The same value then gives the same padding in both apps.
- **Remove hard-coded spacing first.** As of 2026-11-27, 18 non-zero
  `setContentsMargins` and `setSpacing` calls in 13 files under `src/Gui/`
  bypass the style. They are spread across the embedded panels, the message
  list, the reader, attachments, the find bar and the shell header. Route them
  through a small spacing helper during M09, or the scale will miss those
  areas.
- **Use Plasma Opus's setting names.** Store `SpacingScale`, `CornerRadius`,
  `Dividers` and `AccentColor` with Plasma Opus's names, choices and defaults,
  so that values move between the apps without translation.

### Theme profiles

- **Read the format Plasma Opus already writes.** Its exported theme profiles
  are JSON with the format `plasma-opus-theme`, version 1, and values keyed by
  setting name. They are limited to 512 KiB, 100 profiles and 100-character
  names. Import that format with the same limits, apply the keys that have a
  counterpart here, and ignore the rest. Agree with Plasma Opus on a shared
  format name before writing one.
- **Follow a file, not the other app's settings.** For the **Follow Plasma
  Opus** option, watch an exported profile at a documented shared location with
  `KDirWatch`, and wait briefly after a change before applying it. Do not read
  Plasma Opus's own configuration file, whose names are internal to it.
- **Keep personal choices personal.** As in Plasma Opus, never import the
  high-contrast safeguard, and leave mail-only choices such as account and
  folder colors out of shared profiles.
- **Allow overrides.** Let a value be kept local while following, such as
  "follow Plasma Opus except the accent color". Show in the settings which
  values came from Plasma Opus.
- **Guard against format drift.** Keep a sample Plasma Opus version 1 profile
  in the tests, along with a newer-version and an oversized file, so that a
  change on either side fails a test instead of the theme.

## Related caveats and issues

| Caveat                                                                         | Issue                                                                 | Board               |
| ------------------------------------------------------------------------------ | --------------------------------------------------------------------- | ------------------- |
| [Mail tabs](../CAVEATS.md#mail-tabs)                                           | [#497](https://github.com/mikepadiernos/plasma-impresario/issues/497) | ![Backlog][backlog] |
| [Vim mode and shared shortcuts](../CAVEATS.md#vim-mode-and-shared-shortcuts)   | [#498](https://github.com/mikepadiernos/plasma-impresario/issues/498) | ![Backlog][backlog] |
| [Themes and appearance](../CAVEATS.md#themes-and-appearance)                   | [#502](https://github.com/mikepadiernos/plasma-impresario/issues/502) | ![Backlog][backlog] |
| [Accessibility and theming](../CAVEATS.md#accessibility-and-theming)           | [#472](https://github.com/mikepadiernos/plasma-impresario/issues/472) | ![Backlog][backlog] |
| [Window activation for requests](../CAVEATS.md#window-activation-for-requests) | [#467](https://github.com/mikepadiernos/plasma-impresario/issues/467) | ![Backlog][backlog] |

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[defined]: https://img.shields.io/badge/Defined-57606a
[merged]: https://img.shields.io/badge/Merged-8250df
