# Security review

**[Documentation hub](../README.md)** · **[Roadmap](../ROADMAP.md)** ·
**[Pending tasks](../TODO.md)** · **[Caveats](../CAVEATS.md)** ·
**[Edge cases](../EDGE.md)** · **[Security policy](../../SECURITY.md)** ·
**[Release gate](release-gate.md)** · **[Sanitizer runs](sanitizers.md)** ·
**[Project board](https://github.com/users/mikepadiernos/projects/4)**

![Issue #148][badge-issue] ![Recorded 2026-11-30][badge-date]
![Fuzzing: not run][badge-fuzzing]

This page is the source of truth for the static analysis, binary hardening,
dependency and secret checks of
[#148](https://github.com/mikepadiernos/plasma-impresario/issues/148) in
[M13.01](../ROADMAP.md#m13-refinements), run on 2026-11-30. It records what each
tool found, what was fixed, which findings are false positives, what was
deferred and the risks that remain.

> [!IMPORTANT]
>
> These checks find some classes of defects; they do not show that Plasma
> Impresario is secure. Static analyzers miss defects and report many that are
> not real, no check here was run against a live attacker, and nothing was
> fuzzed. Read the [residual risks](#residual-risks) before relying on a
> result.

**Legend:** ![Fixed][fixed] found by this review and fixed ·
![Verified][verified] checked and passing ·
![False positive][false-positive] reviewed, not a defect ·
![Deferred][deferred] accepted for later work, with the issue ·
![Limitation][limitation] a known gap in the review itself

## Contents

- [Summary](#summary)
- [Environment and tools](#environment-and-tools)
- [Binary hardening](#binary-hardening)
- [Static analysis](#static-analysis)
- [Bundled code](#bundled-code)
- [Dependencies](#dependencies)
- [Secrets](#secrets)
- [Fixes](#fixes)
- [Residual risks](#residual-risks)
- [How to repeat](#how-to-repeat)

## Summary

| Area                                  | Result                                                                                                                                                                                                                      |
| ------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [Binary hardening](#binary-hardening) | ![Fixed][fixed] Release builds were not position-independent and had no stack protector, full RELRO or `_FORTIFY_SOURCE`; all six ELF files of a default build pass now                                                     |
| [clang-tidy](#clang-tidy)             | ![Fixed][fixed] 2 defects in the Debug pass; ![Deferred][deferred] 297 narrowing conversions to #483, now [classified](static-analysis.md#clang-tidy-core-guidelines-checks); ![False positive][false-positive] the other 7 |
| [cppcheck](#cppcheck)                 | ![Fixed][fixed] 5 members given safe defaults; ![False positive][false-positive] the rest; ![Limitation][limitation] 2 files not fully checked                                                                              |
| [flawfinder](#flawfinder)             | ![False positive][false-positive] all 94 findings are names that match risky C functions                                                                                                                                    |
| [Bundled code](#bundled-code)         | ![Fixed][fixed] the IMAP codecs read past their input, and a parsed literal size could move the parser backward                                                                                                             |
| [Dependencies](#dependencies)         | ![Verified][verified] every version at or above its minimum, no pending advisory for a direct dependency; ![Limitation][limitation] Mimetic's latest release is several years old                                           |
| [Secrets](#secrets)                   | ![Verified][verified] the only key in the repository is a synthetic test key                                                                                                                                                |
| [Message markup](#residual-risks)     | ![Fixed][fixed] message data in panel tooltips and status banners is plain text; ![Limitation][limitation] 136 other tooltip sites were not audited                                                                         |

## Environment and tools

All checks ran in the headless Fedora 44
[dev container](../../CONTRIBUTING.md#building-outside-plasma) on aarch64, against
the default build type (RelWithDebInfo) with every optional feature the image
provides, including OpenPGP through Mimetic and GpgME.

| Tool       | Version | Scope                                                                                                         |
| ---------- | ------- | ------------------------------------------------------------------------------------------------------------- |
| GCC        | 16.2.1  | The build that the hardening check reads                                                                      |
| readelf    | 2.46.1  | PIE, RELRO, `BIND_NOW`, non-executable stack, stack protector and fortified calls of every ELF file           |
| clang-tidy | 22.1.8  | 361 translation units under `src/`: the security, Unix, core and C++ analyzers, 8 CERT and 23 bugprone checks |
| cppcheck   | 2.22.0  | The same 361 units with the Qt library configuration, warning and portability checks                          |
| flawfinder | 2.0.11  | A lexical scan of `src/` for risky C functions, level 3 and above                                             |
| dnf5       | 5.4.6   | Fedora security advisories for the installed packages                                                         |
| git grep   | —       | Private keys and common access-token formats in tracked files                                                 |

The release gate's narrower clang-tidy pass, with its reviewed baseline, is
unchanged; see [release gate](release-gate.md).

## Binary hardening

Distribution packages add hardening flags of their own, but `install.sh` and a
plain `cmake` build did not. A Release build was linked as a fixed-address
executable (`EXEC`) with partial RELRO, no stack protector and no
`_FORTIFY_SOURCE`, so memory errors were easier to exploit.

`IMPRESARIO_HARDENING`, on by default for GCC and Clang, now adds:

- position-independent executables, through `check_pie_supported()`;
- `-fstack-protector-strong` and `-fstack-clash-protection`;
- `-fcf-protection` on x86 and `-mbranch-protection=standard` on 64-bit Arm;
- `-D_FORTIFY_SOURCE=3`, except in `-O0` and sanitizer builds, and when the
  packager's flags already set it;
- full RELRO (`-z relro -z now`) and a non-executable stack on Linux and BSD.

Each compiler flag is used only when the compiler accepts it.
`-DIMPRESARIO_HARDENING=OFF` turns them all off.

| File                            | Before                | PIE                   | Full RELRO            | Non-executable stack  | Stack protector       | Fortified calls |
| ------------------------------- | --------------------- | --------------------- | --------------------- | --------------------- | --------------------- | --------------- |
| `plasma-impresario`             | `EXEC`, partial RELRO | ![Verified][verified] | ![Verified][verified] | ![Verified][verified] | ![Verified][verified] | 3               |
| `libtrojita_plugins.so`         | —                     | ![Verified][verified] | ![Verified][verified] | ![Verified][verified] | ![Verified][verified] | 2               |
| `libPlasmaImpresarioWidgets.so` | —                     | ![Verified][verified] | ![Verified][verified] | ![Verified][verified] | ![Verified][verified] | 2               |
| Akonadi address book plugin     | —                     | ![Verified][verified] | ![Verified][verified] | ![Verified][verified] | ![Verified][verified] | 2               |
| QtKeychain password plugin      | —                     | ![Verified][verified] | ![Verified][verified] | ![Verified][verified] | ![Verified][verified] | 0               |
| Sonnet spell-check plugin       | —                     | ![Verified][verified] | ![Verified][verified] | ![Verified][verified] | ![Verified][verified] | 0               |

Few calls are fortified because Qt code rarely calls the C library functions
that `_FORTIFY_SOURCE` checks. The x86 flags were not tried, because the
container runs on Arm.

## Static analysis

### clang-tidy

A first pass over the Debug build found two defects behind five findings, fixed
in [`cefeb921`](https://github.com/mikepadiernos/plasma-impresario/commit/cefeb921):
the Plasma Opus keymap import dereferenced a second, unchecked optional value,
reported four times, and a search with no IMAP account open dereferenced a
null message list model in `MainWindow::slotSearchRequested()`. The final pass over the RelWithDebInfo build reported 304 findings:

| Check                                     | Count | Outcome                                                                                                                                                                                                                                                                                               |
| ----------------------------------------- | ----- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `bugprone-narrowing-conversions`          | 297   | ![Deferred][deferred] to [#483](https://github.com/mikepadiernos/plasma-impresario/issues/483), which [classified them](static-analysis.md#clang-tidy-core-guidelines-checks). 181 are `qsizetype` to `int`. The 17 in the IMAP parser were read one by one; one was a defect, [fixed](#bundled-code) |
| `clang-analyzer-cplusplus.NewDeleteLeaks` | 5     | ![False positive][false-positive] each object has a `QObject` parent or deletes itself with `deleteLater()`; the `AppearanceStyle` report is already in the release gate baseline                                                                                                                     |
| `clang-analyzer-core.CallAndMessage`      | 1     | ![False positive][false-positive] `ImapAccess::doConnect()` creates the network watcher together with the model; the analyzer ignores the `Q_ASSERT` that says so in optimized builds                                                                                                                 |
| `bugprone-too-small-loop-variable`        | 1     | ![False positive][false-positive] the `unsigned char` loop in `rfccodecs.cpp` runs to 65                                                                                                                                                                                                              |

### cppcheck

| Finding                                                                                           | Count | Outcome                                                                                                                                                                                                                               |
| ------------------------------------------------------------------------------------------------- | ----- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `uninitMemberVar`, `uninitMemberVarNoCtor`                                                        | 17    | ![Fixed][fixed] signature flags now start `false`, a default status response is `BAD`, and a socket factory without proxy settings respects the system proxy. ![False positive][false-positive] the rest are always brace-initialized |
| `assertWithSideEffect`                                                                            | 5     | ![False positive][false-positive] `accessParser()` only looks the parser up; the asserts do not change state                                                                                                                          |
| `noCopyConstructor`, `noOperatorEq`                                                               | 8     | ![False positive][false-positive] none of the four classes is copied: two are created on the heap, one is a private base of widgets, and the compressors are held by pointer                                                          |
| `nullPointerRedundantCheck`, `identicalInnerCondition`, `ignoredReturnValue`, `dangerousTypeCast` | 4     | ![False positive][false-positive] a guard after use in the startup probe, branches of platform `#if` blocks, a call made for its `ok` result, and an ARGB32 pixel buffer read as `QRgb` in the abook plugin                           |
| `unknownMacro`, `internalAstError`                                                                | 2     | ![Limitation][limitation] `Window.cpp` and `LocalMail/ImapSession.cpp` were not fully checked                                                                                                                                         |

The first Debug pass also reported 3 `preprocessorErrorDirective` errors from
moc output; the final pass excluded the build directory. cppcheck finished all
361 units in 6 seconds at its normal check level, so it is a shallow check.

### flawfinder

| Pattern          | Count | Outcome                                                                                                     |
| ---------------- | ----- | ----------------------------------------------------------------------------------------------------------- |
| `access` (race)  | 86    | ![False positive][false-positive] member names such as `accessParser()`; the code calls no POSIX `access()` |
| `system` (shell) | 4     | ![False positive][false-positive] `QLocale::system()` and `QRandomGenerator::system()`                      |
| `random`         | 4     | ![False positive][false-positive] a parameter name in `RetryBackoff`                                        |

## Bundled code

These sources are compiled into the application and get no distribution
security updates:

| Code                                 | Origin                                            | Result                                                                                                                                                                                                                                                  |
| ------------------------------------ | ------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `src/Imap/Parser/3rdparty/rfccodecs` | KDE IMAP folder-name codec, 2000                  | ![Fixed][fixed] a folder name from the server that ended after `&` or inside a base64 run was read past its end; the quoted-printable encoder read one byte past its input. Each look-ahead is bounded now, with `test_rfccodecs` cases                 |
| `src/Imap/Parser/3rdparty/kcodecs`   | KDE codecs, 2000–2001                             | ![Verified][verified] read with the parser; no finding beyond a narrowing conversion                                                                                                                                                                    |
| `src/Imap/Parser/LowLevelParser`     | Trojitá's own parser                              | ![Fixed][fixed] a literal size of 2^31 or more became negative, passed the bounds check and moved the position backward. Lines from the network were already protected, because the reader rejects such sizes; `test_Imap_LowLevelParser` covers it now |
| `src/Streams/3rdparty/rfc1951`       | Nokia's zlib wrapper for `COMPRESS=DEFLATE`, 2010 | ![Verified][verified] no finding beyond the rule-of-three warnings above                                                                                                                                                                                |
| `src/qwwsmtpclient`                  | wwWidgets SMTP client                             | ![Verified][verified] no finding; covered by `test_SmtpClient` and the live compose tests                                                                                                                                                               |

## Dependencies

Versions found in the container, against the minimums in `CMakeLists.txt`:

| Dependency                | Found        | Minimum | Notes                                                                                                                  |
| ------------------------- | ------------ | ------- | ---------------------------------------------------------------------------------------------------------------------- |
| Qt and Qt WebEngine       | 6.11.2       | 6.7.0   | Qt WebEngine renders untrusted HTML, so its Chromium updates matter most; it comes from the distribution               |
| KDE Frameworks and ECM    | 6.32.0       | 6.26.0  | Sonnet's minimum is 6.21.0                                                                                             |
| GpgME, Gpgmepp and QGpgME | 2.0.1, 2.0.0 | 1.24.0  | Verifies and decrypts messages                                                                                         |
| Mimetic                   | 0.9.8        | —       | ![Limitation][limitation] parses decrypted, untrusted MIME; 0.9.8 is the latest upstream release and several years old |
| KDE PIM (Akonadi)         | 6.8.3        | —       | Optional calendar and contacts                                                                                         |
| QtKeychain                | 0.16.0       | —       | Stores passwords                                                                                                       |
| zlib (zlib-ng compat)     | 2.3.3        | —       | `COMPRESS=DEFLATE`                                                                                                     |
| Ragel                     | 7.0.4        | —       | Generates the RFC 5322 header parser at build time                                                                     |

`dnf updateinfo list --security` listed 7 pending Fedora advisories for the
image, none for a direct dependency. One, for `zstd`, covers a library the
application loads through Qt; distributions ship that fix, and
`tools/dev-container/run.sh --rebuild` updates the image. No Qt or KDE
advisory was checked by hand, so this review does not claim that any version
is free of known vulnerabilities.

## Secrets

```bash
git grep -nIE 'BEGIN ([A-Z]+ )?PRIVATE KEY|BEGIN PGP PRIVATE|gh[pousr]_[A-Za-z0-9]{36}|AKIA[0-9A-Z]{16}|xox[baprs]-[A-Za-z0-9-]+|AIza[0-9A-Za-z_-]{35}|-----BEGIN OPENSSH'
```

The only match is the synthetic TLS key that `test_SmtpClient.cpp` uses for its
local server; no key, certificate or keyring file is tracked. The OpenPGP test
keys are generated at build time.

## Fixes

| Commit                                                                           | Change                                                                                               |
| -------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------- |
| [`cd910104`](https://github.com/mikepadiernos/plasma-impresario/commit/cd910104) | The bundled codecs stop reading past their input                                                     |
| [`b6afdbb9`](https://github.com/mikepadiernos/plasma-impresario/commit/b6afdbb9) | Message data in panel tooltips and status banners is shown as plain text, so it cannot render markup |
| [`cefeb921`](https://github.com/mikepadiernos/plasma-impresario/commit/cefeb921) | The keymap checks its optional value once, and a missing search model is guarded                     |
| [`b67ed079`](https://github.com/mikepadiernos/plasma-impresario/commit/b67ed079) | Builds are hardened by default                                                                       |
| [`3342fdc0`](https://github.com/mikepadiernos/plasma-impresario/commit/3342fdc0) | Signature flags, parser state and socket proxy settings get safe defaults                            |
| [`7b1c1f7e`](https://github.com/mikepadiernos/plasma-impresario/commit/7b1c1f7e) | The parser refuses literal sizes that do not fit the line                                            |
| [`ca377066`](https://github.com/mikepadiernos/plasma-impresario/commit/ca377066) | `security-checks.sh` repeats this review                                                             |

## Residual risks

- **Nothing was fuzzed.** The IMAP parser, the codecs, the RFC 5322 header
  parser and the MIME handling read data an attacker controls. Recommendation:
  add libFuzzer targets for `LowLevelParser::getAnything()`, response parsing,
  `decodeImapFolderName()` and `Rfc5322HeaderParser`, built with
  `IMPRESARIO_SANITIZERS`, and keep their corpora in `tests/`.
- **Narrowing conversions.** 297 conversions to `int` were deferred to
  [#483](https://github.com/mikepadiernos/plasma-impresario/issues/483), whose
  [classification](static-analysis.md#clang-tidy-core-guidelines-checks) fixed
  message numbers above `INT_MAX`. Most take sizes of Qt containers, which stay
  far below 2^31 in practice, and were classified by pattern.
- **Tooltip markup.** Qt renders a tooltip as rich text when it looks like
  markup. The panels that show message data now pass it through
  `plainToolTip()`, but 136 other sites (111 `setToolTip()` calls and 25
  `Qt::ToolTipRole` values) build text from variables, many from folder names
  the server chooses, and were not audited one by one.
- **Mimetic.** Decrypted messages are parsed by a library whose latest
  release is several years old; a defect there is reached only after the user
  opens an encrypted message. Recommendation: fuzz the decrypted-MIME path, or
  replace Mimetic with a maintained parser such as KDE's KMime.
- **Analyzer coverage.** cppcheck did not fully check `Window.cpp` or
  `LocalMail/ImapSession.cpp`, and ran at its normal level; clang-tidy reports
  differ between Debug and optimized builds because `Q_ASSERT` disappears. No
  commercial analyzer was run; PVS-Studio has no aarch64 package and needs a
  license key, see [static analysis](static-analysis.md#pvs-studio).
- **Untested environments.** Hardening was checked on Fedora 44 aarch64 with
  GCC only: not with Clang, not on x86 and not in distribution packages, which
  use their own flags. Real Plasma sessions are
  [M14](../ROADMAP.md#m14-real-plasma-session-verification).

The [security and data protection](../CAVEATS.md#security-and-data-protection)
caveats list the product's other limitations.

## How to repeat

```bash
# Hardening, clang-tidy, cppcheck and flawfinder; reports in build-security-checks
tools/dev-container/run.sh sh tools/dev-container/security-checks.sh

# Pending security advisories for the image
tools/dev-container/run.sh dnf updateinfo list --security
```

`security-checks.sh` fails when a binary lacks hardening or an analyzer cannot
run, and lists every finding for review; findings do not fail it, because most
need a person to judge them. `PLASMA_SECURITY_TIDY=0`,
`PLASMA_SECURITY_CPPCHECK=0` and `PLASMA_SECURITY_FLAWFINDER=0` skip an
analyzer. With four jobs, clang-tidy takes about 6 minutes after the build;
the build itself takes longest on a cold ccache.

[badge-issue]: https://img.shields.io/badge/%23148-Completed-2da44e
[badge-date]: https://img.shields.io/badge/recorded-2026--11--30-1d99f3
[badge-fuzzing]: https://img.shields.io/badge/fuzzing-not_run-6e7781
[deferred]: https://img.shields.io/badge/Deferred-9a6700
[false-positive]: https://img.shields.io/badge/False_positive-57606a
[fixed]: https://img.shields.io/badge/Fixed-1a7f37
[limitation]: https://img.shields.io/badge/Limitation-bc4c00
[verified]: https://img.shields.io/badge/Verified-1a7f37
