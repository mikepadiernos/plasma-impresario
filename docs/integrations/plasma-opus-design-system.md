# Shared design system with Plasma Opus

**[Documentation](../README.md)** · **[Integrations](README.md)** ·
**[Plasma Opus integration](plasma-opus.md)** ·
**[Interface design](../philosophy/designs.md)** ·
**[Roadmap](../ROADMAP.md#m09-themes-and-branding-foundation)**

This page is the source of truth for the appearance contract that Plasma
Impresario shares with [Plasma Opus](https://github.com/mikepadiernos/plasma-opus):
the token names and values, the theme profile format, validation limits and
fallbacks. The user-facing import, follow and export workflow belongs to the
[Plasma Opus integration](plasma-opus.md#themes-and-appearance) guide. Facts
are as of 2026-12-01, checked against this checkout and Plasma Opus `main`
(dc34d2e).

Legend: ![Offscreen tests][offscreen] covered by QtTest in this repository ·
![Exists][exists] implemented in both apps, no dedicated test ·
![Needs verification][needs-verification] not yet checked across both apps ·
![Planned][planned] not implemented

## Contents

- [Status](#status)
- [Sources](#sources)
- [Design principles](#design-principles)
- [Tokens](#tokens)
- [Theme profile contract](#theme-profile-contract)
- [Fallback behavior](#fallback-behavior)
- [Component and layout scope](#component-and-layout-scope)
- [Integration boundaries](#integration-boundaries)
- [Governance](#governance)
- [Verification](#verification)

## Status

Both apps implement the contract independently: Plasma Impresario in
[M09](../ROADMAP.md#m09-themes-and-branding-foundation)
([#268](https://github.com/mikepadiernos/plasma-impresario/issues/268),
merged), Plasma Opus in its M17 and M18. Each app's tests run against its own
copy. `test_PlasmaOpusInterop` also builds Plasma Opus's own profile and
keymap code and exchanges files with it; see [Verification](#verification).

| Area                           | Status                                    | Current behavior                                                                                                                                                                                  | Roadmap                                                                                                                                    |
| ------------------------------ | ----------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------ |
| Shared tokens                  | ![Offscreen tests][offscreen]             | Both apps define the same shared entries; `optionsMatchPlasmaOpus` checks selected choices, ranges and defaults against a copy of Plasma Opus's values kept in the test                           | M09                                                                                                                                        |
| Export for Plasma Opus         | ![Offscreen tests][offscreen]             | Writes `plasma-opus-theme` with Plasma Opus's entry names and without the mail-only tokens; `opusExchange` covers it                                                                              | M09 [#268](https://github.com/mikepadiernos/plasma-impresario/issues/268)                                                                  |
| Import from Plasma Opus        | ![Offscreen tests][offscreen]             | Reads `plasma-impresario-theme` and `plasma-opus-theme` files; `profileRoundTrip` and `opusExchange` cover both                                                                                   | M09 [#268](https://github.com/mikepadiernos/plasma-impresario/issues/268)                                                                  |
| Validation and stylesheets     | ![Offscreen tests][offscreen]             | Same size, count, name and stylesheet limits in both apps; `invalidProfiles` and `styleSheets` cover Plasma Impresario's side                                                                     | M09                                                                                                                                        |
| Cross-repository round trip    | ![Offscreen tests][offscreen]             | `test_PlasmaOpusInterop` exports here, reads and rewrites with Plasma Opus's own `ThemeProfiles` and `KeymapFile`, and imports the result; aliases, fallbacks and validation are compared in code | [#531](https://github.com/mikepadiernos/plasma-impresario/issues/531), [#19](https://github.com/mikepadiernos/plasma-impresario/issues/19) |
| Spacing and theme kept in step | ![Planned][planned]                       | The shared spacing, accent, corner and divider tokens exist; keeping them in step or following Plasma Opus automatically is not implemented                                                       | M13.02 [#487](https://github.com/mikepadiernos/plasma-impresario/issues/487), Development                                                  |
| Real Plasma session            | ![Needs verification][needs-verification] | Blur, translucency and high-contrast suspension have offscreen tests only                                                                                                                         | [M14](../ROADMAP.md#m14-real-plasma-session-verification)                                                                                  |

## Sources

Plasma Impresario:

- `src/UiUtils/Theme.h` and `src/UiUtils/Theme.cpp`: tokens, defaults,
  validation and profile entries.
- `src/UiUtils/ThemeProfiles.h` and `src/UiUtils/ThemeProfiles.cpp`: profile
  format, limits and Plasma Opus aliases.
- `src/UiUtils/StyleSheets.h` and `src/UiUtils/StyleSheets.cpp`: stylesheet
  safety checks.
- `src/Gui/AppearanceManager.cpp` and `src/Gui/ThemeGroup.cpp`: applying
  tokens and the **Themes** settings.
- `tests/Misc/test_Theme.cpp`.

Plasma Opus, on `main`:

- `src/core/opusfilemanager.kcfg`, group `Themes`: tokens and defaults.
- `src/core/themeprofiles.h` and `src/core/themeprofiles.cpp`: profile format
  and limits.
- `src/core/stylesheets.h` and `src/core/stylesheets.cpp`: stylesheet safety
  checks.
- `src/app/appearancestyle.cpp`, `src/app/customstylesheet.cpp` and
  `src/app/mainwindow.cpp`: applying tokens.
- `tests/themeprofilestest.cpp`.

A copy of this page exists only on the unmerged Plasma Opus branch
`docs/shared-design-system-sync-20261129`, not on its `main`.

## Design principles

1. **Plasma-first defaults:** when every option is at its default, the app
   follows Plasma.
2. **Opt-in divergence:** a custom app appearance is explicit and reversible.
3. **Tokenized settings:** appearance is a set of validated tokens, not ad hoc
   styling.
4. **Safe profile exchange:** profile files are data-only JSON; nothing in them
   is executed.
5. **Graceful fallback:** unknown tokens are skipped; invalid values reject the
   profile.
6. **Accessibility over effects:** readability wins when high contrast is
   requested.

## Tokens

Token names are the keys of a profile's `appearance` object and of the
`Themes` settings. Unless the Plasma Opus column says otherwise, Plasma Opus
uses the same name. All tokens below exist in both apps except where marked
mail-only.

### Color and semantic roles

| Token              | Type        | Values                                                    | Plasma Opus |
| ------------------ | ----------- | --------------------------------------------------------- | ----------- |
| `ColorScheme`      | string      | Plasma color scheme name, `preset:light` or `preset:dark` | Same        |
| `AccentColor`      | string      | `plasma`, empty, or an explicit color                     | Same        |
| `CustomColors`     | string list | Role overrides as `Role=#RRGGBB`                          | Same        |
| `PaneTint`         | choice      | `None`, `AllPanes`, `ActivePane`, `InactivePane`          | Same        |
| `PaneTintColor`    | color       | Tint color                                                | Same        |
| `PaneTintStrength` | int         | 1–50, default 10                                          | Same        |

### Surface effects and opacity

| Token                          | Type | Values                                                                                                       | Plasma Opus |
| ------------------------------ | ---- | ------------------------------------------------------------------------------------------------------------ | ----------- |
| `BackgroundBlur`               | bool | KWin blur behind translucent backgrounds when available                                                      | Same        |
| `WindowOpacity`                | int  | 20–100                                                                                                       | Same        |
| `PaneOpacity`                  | int  | 20–100                                                                                                       | Same        |
| `PanelOpacity`                 | int  | 20–100                                                                                                       | Same        |
| `SuspendEffectsInHighContrast` | bool | Suspends blur, translucency, tints, custom corner radii and the stylesheet in high contrast; not in profiles | Same        |

### Shape, dividers and tree lines

| Token                   | Type        | Values                                                      | Plasma Opus |
| ----------------------- | ----------- | ----------------------------------------------------------- | ----------- |
| `CornerRadius`          | choice      | `FollowStyle`, `None`, `Small`, `Medium`, `Large`, `Custom` | Same        |
| `CustomCornerRadius`    | int         | 0–24, default 6                                             | Same        |
| `Dividers`              | choice      | `FollowStyle`, `Thin`, `Hidden`                             | Same        |
| `RevealDividersOnHover` | bool        | Show hidden dividers under the pointer                      | Same        |
| `TreeLines`             | choice      | `FollowStyle`, `Hidden`, `Solid`, `Dotted`                  | Same        |
| `TreeLineColors`        | choice      | `Neutral`, `Single`, `Depth`, `Folder`                      | Same        |
| `TreeLineColor`         | color       | Single tree-line color                                      | Same        |
| `TreeLinePalette`       | string list | 1–8 colors for depth mode                                   | Same        |

### Lists, selection and folders

| Token              | Type        | Values                                                      | Plasma Opus         |
| ------------------ | ----------- | ----------------------------------------------------------- | ------------------- |
| `StripeRows`       | bool        | Alternate row backgrounds in the message list               | `StripeDetailsRows` |
| `HoverHighlight`   | bool        | Highlight rows and items under the pointer                  | Same                |
| `SelectionStyle`   | choice      | `FollowStyle`, `Filled`, `Outlined`, `Rounded`, `AccentBar` | Same                |
| `FolderColorStyle` | choice      | `Icon`, `Badge`, `Name`, `Hidden`                           | Same                |
| `FolderColorRules` | string list | Per-folder colors; not in profiles                          | Same                |
| `MessageListStyle` | choice      | `Rows`, `Cards`                                             | Mail-only           |
| `StripeFolderTree` | bool        | Alternate row backgrounds in the folder tree                | Mail-only           |

### Density and spacing

| Token          | Type | Values                                          | Plasma Opus |
| -------------- | ---- | ----------------------------------------------- | ----------- |
| `SpacingScale` | int  | 50–200 percent of the widget style, default 100 | Same        |

At 100, spacing matches the widget style exactly; 50 to 200 runs from compact
to comfortable in both apps.

### Typography

| Token               | Type   | Values            | Plasma Opus    |
| ------------------- | ------ | ----------------- | -------------- |
| `MessageListFont`   | string | Optional override | `FileListFont` |
| `FolderTreeFont`    | string | Optional override | Same           |
| `TabFont`           | string | Optional override | Same           |
| `StatusBarFont`     | string | Optional override | Same           |
| `MessageHeaderFont` | string | Optional override | Mail-only      |
| `PlainTextFont`     | string | Optional override | Mail-only      |

### Tabs, status bar and motion

| Token              | Type   | Values                                      | Plasma Opus |
| ------------------ | ------ | ------------------------------------------- | ----------- |
| `TabShape`         | choice | `FollowStyle`, `Rounded`, `Square`, `Flat`  | Same        |
| `TabIndicator`     | choice | `Line`, `ThickLine`, `None`; default `Line` | Same        |
| `TabColorStrength` | choice | `Text`, `Tint`, `Strong`                    | Same        |
| `StatusBarStyle`   | choice | `FollowStyle`, `Separated`, `Shaded`        | Same        |
| `Animations`       | choice | `FollowPlasma`, `Reduced`, `Off`            | Same        |

### Optional stylesheet

| Token                 | Type   | Values                                                | Plasma Opus |
| --------------------- | ------ | ----------------------------------------------------- | ----------- |
| `UseCustomStyleSheet` | bool   | Apply the app-local Qt Style Sheet                    | Same        |
| `CustomStyleSheet`    | string | Must pass the [stylesheet checks](#stylesheet-checks) | Same        |

## Theme profile contract

### Format

A profile is a JSON object with these members:

- `format`: `plasma-impresario-theme` or `plasma-opus-theme`.
- `version`: integer, currently `1`; newer versions are rejected.
- `name`: the user-facing profile name.
- `appearance`: the token map.

Plasma Impresario reads both formats. Plasma Opus reads only
`plasma-opus-theme`, so a profile meant for Plasma Opus must be written with
**Export for Plasma Opus**.

### Exchange with Plasma Opus

**Export for Plasma Opus** writes `plasma-opus-theme`, renames the aliased
tokens and omits the mail-only ones. Importing a Plasma Opus profile maps the
aliases back and leaves the mail-only tokens at their defaults.

| Plasma Impresario token | Plasma Opus token   |
| ----------------------- | ------------------- |
| `MessageListFont`       | `FileListFont`      |
| `StripeRows`            | `StripeDetailsRows` |

Omitted from Plasma Opus exports: `MessageListStyle`, `StripeFolderTree`,
`MessageHeaderFont` and `PlainTextFont`. The stylesheet is exported only when
**Include the stylesheet** is checked.

### Excluded from profiles

Both apps leave `FolderColorRules` and `SuspendEffectsInHighContrast` out of
profiles (`Theme::profileEntries()` here, `ThemeProfiles::items()` in Plasma
Opus). Both settings stay local to each app.

### Validation limits

These limits are the same in both apps:

| Check          | Limit                                                             |
| -------------- | ----------------------------------------------------------------- |
| File size      | At most 512 KiB                                                   |
| Saved profiles | At most 100                                                       |
| Profile name   | Trimmed, non-empty, at most 100 characters, no control characters |
| Unknown token  | Skipped with a warning                                            |
| Invalid value  | The whole profile is rejected                                     |
| Missing token  | Takes its default                                                 |
| Values         | Colors, ranges and choices are validated per token type           |

### Stylesheet checks

Both apps apply the same checks before using a stylesheet:

- At most 64 KiB and 2000 rules.
- No `@` rules such as `@import`.
- No `qproperty-` declarations.
- `url()` only for Qt resources (`:/` or `qrc:/`).
- Balanced comments, quotes, braces and parentheses.

## Fallback behavior

1. A missing or invalid profile keeps the current app appearance. A followed
   file that cannot be read is skipped and logged; the Themes settings explain it when they open.
2. An unknown token in a profile is skipped; the rest applies.
3. A missing token takes its default.
4. In high contrast, with `SuspendEffectsInHighContrast` on, effects and
   custom style elements that hurt readability are suspended.
5. A missing color scheme is reported, and Plasma's colors are used until it
   is installed again; the saved reference is kept.

### Followed file limits

The followed file is watched by path, not by directory. These limits are
accepted for the current milestone and are shown in the Themes settings:

- A file that is missing when it is chosen is not picked up if it appears
  later. Follow it again after it is created.
- A deleted file keeps the current appearance. If it is recreated, choose
  Stop Following, then follow it again.
- Atomic saves (write a temporary file, then rename it over the original) are
  followed.

Watching the file's directory would remove the first two limits. It is tracked
as a caveat issue, not a milestone item.

## Component and layout scope

The tokens style these components in both apps:

- Navigation trees and list or detail panes.
- Tab strips and status surfaces.
- Toolbars and action surfaces.
- Selection, hover and focus treatment.
- Divider, corner radius and spacing rhythm.

At icon sizes of 24 logical pixels and below, use symbolic icons where
supported to stay readable across themes.

Tokens stay layout-agnostic: they style shared surfaces and interactions
without forcing a panel arrangement. Appearance stays consistent across the
header, left, middle and right columns and footer described in
[Interface design](../philosophy/designs.md), and across file, sidebar,
embedded, sliding and floating panes where they reuse shared controls.

## Integration boundaries

The appearance contract follows the cross-app
[boundaries](https://github.com/mikepadiernos/plasma-opus/blob/main/docs/integrations/plasma-impresario.md#boundaries)
recorded by Plasma Opus:

- Neither app writes the other's private configuration.
- Profiles move only through explicit import and export or a documented
  shared location.
- Applying a shared appearance stays opt-in, previewable and reversible.
- Unknown or future tokens must not break local settings.
- Shared context uses standard desktop interfaces such as Plasma Activities,
  not private app protocols.

## Governance

1. Treat this page as a versioned contract and keep the Plasma Opus copy in
   step.
2. Additive token changes stay backward compatible.
3. A breaking token change needs a profile `version` bump, a migration plan in
   both repositories and explicit fallback behavior.
4. Keep token names stable; add a token rather than change one's meaning.
5. Keep shared and app-specific tokens clearly separated in the tables above.

## Verification

| Check                                                   | Status                                    | Evidence                                                                      |
| ------------------------------------------------------- | ----------------------------------------- | ----------------------------------------------------------------------------- |
| Same token names and choices for shared tokens          | ![Offscreen tests][offscreen]             | `optionsMatchPlasmaOpus`; names compared with Plasma Opus's `Themes` group    |
| Plasma-aligned defaults                                 | ![Exists][exists]                         | Default values in `Theme.cpp` and `opusfilemanager.kcfg`                      |
| Validation and sanitization on import                   | ![Offscreen tests][offscreen]             | `invalidProfiles` here, `themeprofilestest.cpp` in Plasma Opus                |
| Unknown tokens skipped                                  | ![Offscreen tests][offscreen]             | `opusExchange` here; the same warning path in Plasma Opus                     |
| Stylesheet checks                                       | ![Offscreen tests][offscreen]             | `styleSheets` here; the same limits in Plasma Opus `stylesheets.h`            |
| Alias mapping and mail-only omission                    | ![Offscreen tests][offscreen]             | `opusExchange`                                                                |
| Export here, import into Plasma Opus, and back          | ![Offscreen tests][offscreen]             | `test_PlasmaOpusInterop` through `tools/dev-container/plasma-opus-interop.sh` |
| Shared defaults agree, but for one exception            | ![Offscreen tests][offscreen]             | `sharedDefaultsMatch`; see [deliberate exceptions](#deliberate-exceptions)    |
| Invalid, unknown and missing options handled alike      | ![Offscreen tests][offscreen]             | `validationAgrees`, ten cases read by both apps                               |
| Workspace and Activity changes keep appearance explicit | ![Needs verification][needs-verification] | [M14](../ROADMAP.md#m14-real-plasma-session-verification)                     |

### Cross-repository checks

`tools/interop/plasma-opus` builds Plasma Opus's real `ThemeProfiles` and
`KeymapFile` code into a small command-line tool, `plasma-opus-interop`, from a
`git archive` copy of a Plasma Opus checkout; the checkout, its configuration
and any running instance are only read. `tests/Misc/test_PlasmaOpusInterop.cpp`
then exchanges files with it:

| Case                              | What it checks                                                                                                   |
| --------------------------------- | ---------------------------------------------------------------------------------------------------------------- |
| `themeWrittenForOpusIsReadByOpus` | Every option exported for Plasma Opus is known there and read unchanged, aliases included, with no warnings      |
| `themeRoundTripThroughOpus`       | A profile re-exported by Plasma Opus comes back with every shared value; mail-only options fall back to defaults |
| `opusDefaultsAreRead`             | Plasma Opus's defaults import unchanged; options only Plasma Opus has are skipped with one warning each          |
| `sharedDefaultsMatch`             | Both apps default the shared options alike, with the one exception below                                         |
| `validationAgrees`                | Ten files, from empty to oversized, are accepted or rejected by both apps with the same number of warnings       |
| `keymapRoundTripThroughOpus`      | Vim mode, hints, hint delay and sequence timeout survive a trip through Plasma Opus's keymap reader and writer   |
| `opusKeymapIsRead`                | Plasma Opus's own actions are ignored and named here; a timeout that waits for Escape is adjusted to the maximum |
| `ownKeymapFormatIsRefusedByOpus`  | Plasma Opus refuses Plasma Impresario's own keymap format rather than guessing                                   |

Run it from the host with a configured build directory:

```sh
tools/dev-container/plasma-opus-interop.sh build-container ../plasma-opus origin/main
```

Recorded on 2026-12-01 against Plasma Opus `dc34d2e` (`origin/main`): all 8
cases pass, 17 rows with the validation files, in three runs. The test is skipped when `PLASMA_OPUS_INTEROP` is not set, so the
regular suite does not need a Plasma Opus checkout.

### Deliberate exceptions

| Option                               | Plasma Impresario | Plasma Opus | Reason                                                                                 |
| ------------------------------------ | ----------------- | ----------- | -------------------------------------------------------------------------------------- |
| `StripeRows` and `StripeDetailsRows` | On                | Off         | Striped rows help scan a dense message list; a file manager's Details view stays plain |

The exception affects only the defaults. An exported value is carried across
unchanged in both directions.

Still for [M14](../ROADMAP.md#m14-real-plasma-session-verification): exchanging
profiles with a running Plasma Opus in a Plasma session, and **Follow Plasma Opus
File…** reacting to its changes there.

[exists]: https://img.shields.io/badge/Exists-1a7f37
[needs-verification]: https://img.shields.io/badge/Needs_verification-0969da
[offscreen]: https://img.shields.io/badge/Offscreen_tests-0969da
[planned]: https://img.shields.io/badge/Planned-6e7781
