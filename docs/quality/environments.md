# Environments and configurations

**[Documentation hub](../README.md)** · **[Roadmap](../ROADMAP.md)** ·
**[Pending tasks](../TODO.md)** · **[Bugs](../BUGS.md)** ·
**[Caveats](../CAVEATS.md)** · **[Edge cases](../EDGE.md)** ·
**[Installation](../INSTALL.md)** · **[Accessibility audit](accessibility.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

![Issue #147][badge-issue] ![Recorded 2026-11-30][badge-date]
![Plasma session: M14][badge-session]

This page is the source of truth for which accessibility, translation, display
scaling, optional-dependency and distribution configurations have been checked,
how, and which have not. It records the review for
[#147](https://github.com/mikepadiernos/plasma-impresario/issues/147) on 2026-11-30. Real Plasma sessions are checked in
[M14](../ROADMAP.md#m14-real-plasma-session-verification); nothing on this page
claims behavior in one.

**Legend:** ![Verified][verified] checked and working ·
![Fixed][fixed] a problem found by this review and fixed ·
![Limitation][limitation] known limitation, see [caveats](../CAVEATS.md) ·
![Not validated][not-validated] not tried

> [!NOTE]
>
> All checks ran in Linux containers on aarch64: the headless Fedora 44
> [dev container](../../CONTRIBUTING.md#building-outside-plasma) with Qt 6.11.2
> and KDE Frameworks 6.32, offscreen (`QT_QPA_PLATFORM=offscreen`), and clean
> distribution images for the package checks. They show what the code does
> with Qt's platform abstractions, not how it looks or sounds on a desktop.

## Contents

- [Summary](#summary)
- [Accessibility](#accessibility)
- [Translations](#translations)
- [Display scaling](#display-scaling)
- [Optional dependencies](#optional-dependencies)
- [Distributions](#distributions)
- [Environments not tested](#environments-not-tested)
- [How to repeat](#how-to-repeat)

## Summary

| Area                                            | Result                                                                                                                        |
| ----------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------- |
| [Accessibility](#accessibility)                 | ![Verified][verified] offscreen audit at six scale factors and right to left; ![Not validated][not-validated] Orca and Plasma |
| [Translations](#translations)                   | ![Limitation][limitation] inherited catalogs cover at most 59% of the Qt strings; the KDE domain has no catalog               |
| [Display scaling](#display-scaling)             | ![Verified][verified] layouts readable at 1, 1.25, 1.5 and 2; ![Fixed][fixed] the test could not express fractional ratios    |
| [Optional dependencies](#optional-dependencies) | ![Fixed][fixed] the build without Qt WebEngine did not link and lacked five navigation actions; both pass now                 |
| [Distributions](#distributions)                 | ![Verified][verified] package names on five distributions; ![Fixed][fixed] three wrong or missing mappings                    |

## Accessibility

| Check                                                          | Configuration                              | Result                                                                                                                                                                                  |
| -------------------------------------------------------------- | ------------------------------------------ | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `test_AccessibilityAudit`, `test_Accessibility`                | `QT_SCALE_FACTOR` 1, 1.25, 1.5, 1.75, 2, 3 | ![Verified][verified] every run passes                                                                                                                                                  |
| `test_AccessibilityAudit`, `test_Accessibility`, layout checks | Right to left (`-reverse`)                 | ![Verified][verified] pass                                                                                                                                                              |
| `test_MainWindowAccounts`, each slot in its own process        | Right to left (`-reverse`)                 | ![Fixed][fixed] one test assumed left-to-right arrow keys for collapsing a group; all slots pass except the known [#540](https://github.com/mikepadiernos/plasma-impresario/issues/540) |
| Screen reader, Breeze High Contrast, keyboard-only use         | Plasma session                             | ![Not validated][not-validated] [M14](../ROADMAP.md#m14-real-plasma-session-verification)                                                                                               |

In a right-to-left layout the message list keeps `QTreeView`'s mirrored keys:
Right collapses a group and Left expands it, as in other KDE applications. The
[accessibility audit](accessibility.md) lists what the offscreen checks cover.

Running all `test_MainWindowAccounts` slots in one process fails in both
directions: `messageListFiltersOffline` sees a status text left by an earlier
slot, and `oauthAccountsOfferSignIn` reaches the 300-second watchdog. ctest
runs each slot separately, where both pass, so this is a test-isolation limit
rather than a product fault.

## Translations

| Domain                                                      | Strings | Catalogs                                                      | Coverage                                                                                                                     |
| ----------------------------------------------------------- | ------- | ------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------- |
| `trojita_qt`, inherited `tr()` strings, loaded from `poqm/` | 1,451   | 44 languages, installed as `.qm` and loaded                   | ![Limitation][limitation] at most 59% (ar, ca, cs, es, fi, fr, he, it, ka, nl, pt_BR, ru, sk, sl, sv, tr, uk); de 58%; ja 0% |
| `plasma-impresario`, `i18n()` strings                       | 1,810   | ![Limitation][limitation] none; `po/` holds only the handbook | English only                                                                                                                 |

- `Messages.sh` extracts the `i18n()` strings with `xgettext` without errors,
  so a catalog can be started.
- A sweep for user-visible literals outside `tr()` and `i18n()` found only
  object names, icon names and a style-sheet example.
- A translated locale therefore shows a mixed interface: inherited strings in
  the user's language, newer ones in English. The audit and layout tests pass
  with `LANGUAGE` set to `de`, `ar` and `ja`, but that shows only that the
  layouts do not break; it does not show that translations are loaded.
- The limitation and its recommendation are in the
  [accessibility caveat](../CAVEATS.md#accessibility-and-theming)
  ([#472](https://github.com/mikepadiernos/plasma-impresario/issues/472)).

## Display scaling

`test_LayoutReadability` checks the wide and compact layouts at 800x600,
1366x768 and 2560x1440, in both densities, with 10 and 16 pt text.

| ctest entry                       | Device pixel ratio | Offscreen screen                               | Result                |
| --------------------------------- | ------------------ | ---------------------------------------------- | --------------------- |
| `test_LayoutReadability`          | 1                  | default                                        | ![Verified][verified] |
| `test_LayoutReadabilityScaled125` | 1.25               | `tests/Gui/offscreen-scale125.json`, 2400x1500 | ![Verified][verified] |
| `test_LayoutReadabilityScaled150` | 1.5                | `tests/Gui/offscreen-scale150.json`, 2880x1800 | ![Verified][verified] |
| `test_LayoutReadabilityScaled`    | 2                  | `tests/Gui/offscreen-hidpi.json`, 2560x1600    | ![Verified][verified] |

![Fixed][fixed] The test compared the ratio as a whole number, so fractional
ratios could not be checked; it now compares the real value, and the 1.25 and
1.5 entries are new. Runs with only `QT_SCALE_FACTOR` set fail at 1.5 and
above because Qt's default offscreen screen is 800x600 physical pixels, 533
logical pixels wide at 1.5, which clamps the window below the test's smallest
size; with a realistic screen they pass.

## Optional dependencies

| Configuration                                                                 | Build                                   | Tests                                                                                                                                                                                                                                                                                        |
| ----------------------------------------------------------------------------- | --------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Every optional feature on (the dev container's `build-container`)             | ![Verified][verified]                   | ![Verified][verified] 263 of 266 pass; the failures are the open bugs [#539](https://github.com/mikepadiernos/plasma-impresario/issues/539), [#540](https://github.com/mikepadiernos/plasma-impresario/issues/540) and [#541](https://github.com/mikepadiernos/plasma-impresario/issues/541) |
| Every optional feature off, including Qt WebEngine (`WITH_*=OFF`, 14 options) | ![Fixed][fixed] did not link; links now | ![Verified][verified] 254 of 256 pass; the failures are [#539](https://github.com/mikepadiernos/plasma-impresario/issues/539) and [#541](https://github.com/mikepadiernos/plasma-impresario/issues/541)                                                                                      |
| Intermediate combinations                                                     | ![Not validated][not-validated]         | ![Not validated][not-validated]                                                                                                                                                                                                                                                              |

Fixed in the build without Qt WebEngine:

- ![Fixed][fixed] The shortcut overview cast to the reader class, which does
  not exist in that build; the application failed to link.
- ![Fixed][fixed] Next and previous unread, next and previous message, and
  mark read and go to the next unread were missing from the menus and the
  message list. They now work from the list alone.
- ![Fixed][fixed] Three tests that need the reader, the address widgets or a
  password store are built or run only when those are present.
- ![Limitation][limitation] The embedded panels sit beside the reader and are
  not created without it, so **View > Embedded Panels** is absent. The
  installer already calls this build incomplete; see
  [the caveat](../CAVEATS.md#limitations-without-a-caveat-issue).

## Distributions

Each check ran `./install.sh --deps` in a clean image and resolved every
package it names with that distribution's own tools, so virtual packages and
provides count. Repository versions were read at the same time.

| Distribution        | Packages resolved                         | Qt     | KDE Frameworks | Result                                                                                |
| ------------------- | ----------------------------------------- | ------ | -------------- | ------------------------------------------------------------------------------------- |
| Fedora 44           | 35 of 35 (`dnf repoquery --whatprovides`) | 6.11.2 | 6.32           | ![Verified][verified] also the dev container's full build and test suite              |
| Debian sid          | 35 of 35 (`apt-get install -s`)           | 6.11.2 | 6.32           | ![Verified][verified]                                                                 |
| Ubuntu 26.04        | 35 of 35 (`apt-get install -s`)           | 6.10.2 | 6.24           | ![Limitation][limitation] names resolve, but KDE Frameworks is below the 6.26 minimum |
| openSUSE Tumbleweed | 34 of 34 (repository listing)             | 6.12.0 | 6.32           | ![Verified][verified] names only; `zypper` could not refresh through this network     |
| Arch                | 34 of 35 (official package search)        | 6.12.1 | 6.32           | ![Verified][verified] `mimetic` is in the AUR, as the installer says                  |

Fixed in the installer:

- ![Fixed][fixed] Fedora 42 and later ship `zlib-devel` as a provide of
  `zlib-ng-compat-devel`. The installer looked packages up with `dnf info`,
  which sees only package names, and skipped it; it now uses
  `dnf repoquery --whatprovides`.
- ![Fixed][fixed] Debian names the Qt 6 QtKeychain package
  `qtkeychain-qt6-dev`, not `qt6keychain-dev`.
- ![Fixed][fixed] The address book, calendar and KDE Online Accounts packages
  are now mapped on Debian, and the crypto, QtKeychain, address book, calendar
  and KDE Online Accounts packages on openSUSE. `--deps` no longer says
  "install its development files" on either.

A full `--install-deps` run downloads about 870 packages. On Fedora 44 the
transaction resolved, but mirrors timed out during the download, so no
distribution other than Fedora 44 and CachyOS has built the application yet.

## Environments not tested

| Environment                                          | Status                          | Where it is checked                                                   |
| ---------------------------------------------------- | ------------------------------- | --------------------------------------------------------------------- |
| A real Plasma 6 session, on Wayland or X11           | ![Not validated][not-validated] | [M14](../ROADMAP.md#m14-real-plasma-session-verification)             |
| Orca, Breeze High Contrast and keyboard-only use     | ![Not validated][not-validated] | [M14](../ROADMAP.md#m14-real-plasma-session-verification)             |
| Fractional scaling by the compositor                 | ![Not validated][not-validated] | [M14](../ROADMAP.md#m14-real-plasma-session-verification)             |
| x86_64 beyond CachyOS                                | ![Not validated][not-validated] | [M14](../ROADMAP.md#m14-real-plasma-session-verification)             |
| Ubuntu's renderer sandbox profile                    | ![Not validated][not-validated] | [#512](https://github.com/mikepadiernos/plasma-impresario/issues/512) |
| Full builds on Arch, Debian, Ubuntu and openSUSE     | ![Not validated][not-validated] | Package names only, above                                             |
| Intermediate optional-dependency combinations        | ![Not validated][not-validated] | Only all on and all off are built                                     |
| The minimum versions, Qt 6.7 and KDE Frameworks 6.26 | ![Not validated][not-validated] | Every image tried ships newer or older versions                       |
| Loaded translations in any language                  | ![Not validated][not-validated] | [#472](https://github.com/mikepadiernos/plasma-impresario/issues/472) |

## How to repeat

```bash
# Accessibility at a scale factor and right to left
QT_SCALE_FACTOR=1.5 QT_QPA_PLATFORM=offscreen ./build/test_AccessibilityAudit
QT_QPA_PLATFORM=offscreen ./build/test_AccessibilityAudit -reverse

# Layouts at every device pixel ratio
QT_QPA_PLATFORM=offscreen ctest --test-dir build -R LayoutReadability

# The build with every optional feature off
cmake -S . -B build-minimal -G Ninja -DWITH_WEBENGINE=OFF \
  -DWITH_CRYPTO_MESSAGES=OFF -DWITH_GPGMEPP=OFF -DWITH_MIMETIC=OFF \
  -DWITH_QTKEYCHAIN_PLUGIN=OFF -DWITH_SONNET_PLUGIN=OFF \
  -DWITH_KNOTIFICATIONS=OFF -DWITH_KFILEMETADATA=OFF \
  -DWITH_AKONADIADDRESSBOOK_PLUGIN=OFF -DWITH_AKONADI_CALENDAR=OFF \
  -DWITH_KACCOUNTS=OFF -DWITH_PLASMA_WIDGETS=OFF -DWITH_RAGEL=OFF -DWITH_ZLIB=OFF
cmake --build build-minimal
QT_QPA_PLATFORM=offscreen ctest --test-dir build-minimal

# The packages the installer maps on this machine
./install.sh --deps
```

[badge-issue]: https://img.shields.io/badge/%23147-Completed-2da44e
[badge-date]: https://img.shields.io/badge/recorded-2026--11--30-1d99f3
[badge-session]: https://img.shields.io/badge/Plasma_session-M14-6e7781
[fixed]: https://img.shields.io/badge/Fixed-1a7f37
[limitation]: https://img.shields.io/badge/Limitation-bc4c00
[not-validated]: https://img.shields.io/badge/Not_validated-6e7781
[verified]: https://img.shields.io/badge/Verified-1a7f37
