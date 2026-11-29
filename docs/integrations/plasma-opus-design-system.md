# Plasma Impresario × Plasma Opus shared design system

**[Documentation](../README.md)** · **[Integrations](README.md)** ·
**[Plasma Opus integration](plasma-opus.md)** ·
**[Interface design](../philosophy/designs.md)** ·
**[Roadmap](../ROADMAP.md#m09-themes-and-branding-foundation)**

Design-system contract snapshot recorded on 2026-11-28.

## Purpose

Define one shared, implementation-backed design system for **Plasma Impresario**
and **Plasma Opus** so users can keep a coherent appearance and interaction feel
across mail and file workflows without changing global Plasma settings.

This contract is based on current implementation in:

- `src/UiUtils/Theme.h` and `src/UiUtils/Theme.cpp`
- `src/UiUtils/ThemeProfiles.h` and `src/UiUtils/ThemeProfiles.cpp`
- `src/Gui/AppearanceManager.h` and `src/Gui/AppearanceManager.cpp`

## Status

- **Defined in Plasma Impresario:** yes
- **Export/import profile interop implemented:** yes
- **Shared contract fully implemented in both apps:** pending cross-repo adoption

## Design principles

1. **Plasma-first defaults:** if all options are default, the app follows Plasma.
2. **Opt-in divergence:** custom app appearance must be explicit and reversible.
3. **Tokenized settings:** appearance is represented as validated tokens, not ad hoc styling.
4. **Safe profile exchange:** profile files are data-only JSON; no code execution.
5. **Graceful fallback:** unknown/invalid values are ignored with safe defaults.

## Foundation tokens (shared)

The token names below are the canonical keys used in profile data.

### 1) Color and semantic roles

| Token              | Type        | Notes                                                        |
| ------------------ | ----------- | ------------------------------------------------------------ |
| `ColorScheme`      | string      | Plasma scheme name or preset (`preset:light`, `preset:dark`) |
| `AccentColor`      | string      | `plasma`, empty, or explicit color                           |
| `CustomColors`     | string list | Role-based overrides (`Role=#RRGGBB`)                        |
| `PaneTint`         | choice      | `None`, `AllPanes`, `ActivePane`, `InactivePane`             |
| `PaneTintColor`    | color       | Tint color                                                   |
| `PaneTintStrength` | int         | 1–50                                                         |

### 2) Surface effects and opacity

| Token                          | Type | Notes                                                                |
| ------------------------------ | ---- | -------------------------------------------------------------------- |
| `BackgroundBlur`               | bool | Uses KWin blur when available                                        |
| `WindowOpacity`                | int  | 20–100                                                               |
| `PaneOpacity`                  | int  | 20–100                                                               |
| `PanelOpacity`                 | int  | 20–100                                                               |
| `SuspendEffectsInHighContrast` | bool | Disables blur/tints/translucency/radius adjustments in high contrast |

### 3) Shape, dividers and tree lines

| Token                   | Type        | Notes                                                       |
| ----------------------- | ----------- | ----------------------------------------------------------- |
| `CornerRadius`          | choice      | `FollowStyle`, `None`, `Small`, `Medium`, `Large`, `Custom` |
| `CustomCornerRadius`    | int         | 0–24                                                        |
| `Dividers`              | choice      | `FollowStyle`, `Thin`, `Hidden`                             |
| `RevealDividersOnHover` | bool        | Divider visibility behavior                                 |
| `TreeLines`             | choice      | `FollowStyle`, `Hidden`, `Solid`, `Dotted`                  |
| `TreeLineColors`        | choice      | `Neutral`, `Single`, `Depth`, `Folder`                      |
| `TreeLineColor`         | color       | Single tree-line color                                      |
| `TreeLinePalette`       | string list | 1–8 colors for depth mode                                   |

### 4) Density and spacing

| Token          | Type | Notes               |
| -------------- | ---- | ------------------- |
| `SpacingScale` | int  | 50–200, default 100 |

Shared spacing intent:

- 100 = match widget style spacing exactly.
- 50–200 = compact-to-comfortable range shared with Plasma Opus.

### 5) Typography

| Token             | Type   | Notes                                    |
| ----------------- | ------ | ---------------------------------------- |
| `MessageListFont` | string | In Opus export, mapped to `FileListFont` |
| `FolderTreeFont`  | string | Optional override                        |
| `TabFont`         | string | Optional override                        |
| `StatusBarFont`   | string | Optional override                        |

Mail-specific typography tokens (Impresario-only):

- `MessageHeaderFont`
- `PlainTextFont`

### 6) Tabs and motion

| Token              | Type   | Notes                                      |
| ------------------ | ------ | ------------------------------------------ |
| `TabShape`         | choice | `FollowStyle`, `Rounded`, `Square`, `Flat` |
| `TabIndicator`     | choice | `Line`, `ThickLine`, `None`                |
| `TabColorStrength` | choice | `Text`, `Tint`, `Strong`                   |
| `Animations`       | choice | `FollowPlasma`, `Reduced`, `Off`           |

### 7) Optional stylesheet

| Token                 | Type   | Notes                              |
| --------------------- | ------ | ---------------------------------- |
| `UseCustomStyleSheet` | bool   | Enables custom QSS                 |
| `CustomStyleSheet`    | string | Must pass stylesheet safety checks |

## Component-level intent

The shared design system applies to these component classes across both apps:

- Navigation trees and list/detail panes
- Tab strips and status surfaces
- Toolbars and action surfaces
- Selection, hover and focus treatment
- Divider, corner-radius and spacing rhythm

At icon sizes of 24 px and below, use symbolic icons where supported to preserve
cross-theme readability.

## Theme profile contract

### Format

- `format`: `plasma-impresario-theme` or `plasma-opus-theme`
- `version`: integer, current **1**
- `name`: user-facing profile name
- `appearance`: token map

### Interop mapping rules

When exchanging with Plasma Opus:

| Impresario token  | Opus token          |
| ----------------- | ------------------- |
| `MessageListFont` | `FileListFont`      |
| `StripeRows`      | `StripeDetailsRows` |

Impresario mail-only tokens are omitted in Opus-target exports:

- `MessageListStyle`
- `StripeFolderTree`
- `MessageHeaderFont`
- `PlainTextFont`

### Validation and safety constraints

From current implementation:

- Maximum profile file size: **512 KiB**.
- Unknown tokens: skipped with warnings.
- Invalid token values: import rejected for safety.
- Profile names: non-empty, <= 100 chars, no control characters.
- Stylesheet payload: validated before acceptance.
- Color, range and choice values: strictly validated per token type.

### Fallback behavior

1. Invalid or missing profile → keep existing app appearance.
2. Unknown token in profile → ignore that token only.
3. Missing token in profile → use token default.
4. High-contrast mode + suspension enabled → auto-disable effects and custom
   style elements that hurt readability.
5. Missing scheme/accent source → fall back to active Plasma palette.

## Governance (shared between apps)

1. Treat this document as a **versioned contract**.
2. Additive token changes should preserve backward compatibility.
3. Breaking token changes require:
   - profile `version` bump,
   - migration plan in both repos,
   - explicit fallback behavior.
4. Keep token names stable; prefer new tokens over semantic drift.
5. Validate with import/export round-trip tests in both apps.

## Adoption checklist

For both Plasma Impresario and Plasma Opus:

- [ ] Use the same token vocabulary and value ranges.
- [ ] Keep interop mapping tests passing.
- [ ] Keep defaults Plasma-aligned.
- [ ] Enforce validation/sanitization on import.
- [ ] Preserve graceful fallback for unknown future tokens.
- [ ] Document any app-specific tokens as non-shared.

## Recommended next step

Mirror this file into the Plasma Opus repository (same path under `docs/integrations/`) and track contract revisions by date in both projects so the specs stay synchronized.
