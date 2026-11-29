# Installation and builds

**[Documentation hub](README.md)** · **[Application](../README.md)** ·
**[Roadmap](ROADMAP.md)** · **[Caveats](CAVEATS.md)** ·
**[Compatibility](philosophy/compatibility.md)** ·
**[Security](../SECURITY.md)** · **[Contributing](../CONTRIBUTING.md)**

This guide is the source of truth for `install.sh`: its options, the
distributions it supports, the files it installs and how to fix what goes
wrong. The installer checks build dependencies, builds Plasma Impresario with
the WebEngine message reader and installs it to `$HOME/.local`. Checked
against `install.sh` and `CMakeLists.txt` as of 2026-11-29.

Legend: ![Verified][verified] tried and working ·
![Needs verification][needs-verification] implemented, not yet tried there ·
![Limitation][limitation] works with a known gap ·
![Unsupported][unsupported] outside the product scope ·
![Backlog][backlog] project board status

## Contents

- [Install](#install)
- [Options](#options)
- [Supported platforms](#supported-platforms)
  - [Renderer sandbox on Ubuntu](#renderer-sandbox-on-ubuntu)
- [Requirements by distribution](#requirements-by-distribution)
- [What gets installed](#what-gets-installed)
- [Updating Plasma Impresario](#updating-plasma-impresario)
- [Upgrading from Trojitá or Plasma
  Mail](#upgrading-from-trojitá-or-plasma-mail)
- [Where data is stored](#where-data-is-stored)
- [Uninstalling](#uninstalling)
- [Launch and troubleshooting](#launch-and-troubleshooting)
- [Security](#security)
- [Development checks](#development-checks)

## Install

```bash
./install.sh
```

The installer runs these steps in order and stops at the first one that
fails:

1. **Checks the options.** `--prefix` must be an absolute path, and
   `--check-deps` cannot be combined with `--no-deps` or `--build-only`.
2. **Installs missing packages**, unless `--no-deps` is given. It reads
   `/etc/os-release`, picks the package manager for the first recognized
   value of `ID` or `ID_LIKE`, checks the
   [listed packages](#requirements-by-distribution) and installs only the
   missing ones, with `sudo` when not run as root. It fails rather than pick
   an unrelated package manager. With `--check-deps`, it stops here and
   prints "Package check complete; CMake requirements were not verified."
3. **Checks the build tools.** `cmake` and `ninja` must be on `PATH`.
4. **Resets a stale build cache.** If `CMakeCache.txt` in the build directory
   was made for another source directory or generator, the installer removes
   it and `CMakeFiles/` and prints "Resetting stale CMake cache …".
5. **Configures and builds** with Ninja: `RelWithDebInfo`,
   `BUILD_TESTING=OFF`, `WITH_WEBENGINE=ON`, `QT_MAJOR_VERSION=6`,
   `CMAKE_INSTALL_LIBDIR=lib` and an RPATH of `PREFIX/lib`. With
   `--build-only`, it stops after the build.
6. **Installs to the prefix**, using `sudo` only when the prefix, or its
   nearest existing parent, is not writable. CMake points both
   [launchers](#what-gets-installed) at the installed binary and refreshes the
   hicolor icon cache.
7. **Adds a renderer sandbox profile** for AppArmor where the system
   restricts unprivileged user namespaces, as Ubuntu 24.04 and later do. See
   [renderer sandbox on Ubuntu](#renderer-sandbox-on-ubuntu). Skipped for
   renderer-free builds.
8. **Replaces older Trojitá or Plasma Mail installations** and makes Plasma
   Impresario the mail handler wherever the user chose them, unless
   `--keep-legacy` is given. See
   [upgrading](#upgrading-from-trojitá-or-plasma-mail).

```mermaid
flowchart TD
    A["./install.sh"] --> B["Check options"]
    B --> C{"--no-deps?"}
    C -->|no| D["Detect distribution, install missing packages"]
    C -->|yes| F
    D --> E{"--check-deps?"}
    E -->|yes| X["Stop after the package check"]
    E -->|no| F["Check cmake and ninja"]
    F --> G["Reset a stale CMake cache"]
    G --> H["Configure and build"]
    H --> I{"--build-only?"}
    I -->|yes| Y["Stop after the build"]
    I -->|no| J["Install, fix launchers, refresh icon cache"]
    J --> K["AppArmor profile, where needed"]
    K --> L["Convert legacy installations and mail handler"]
```

On unsupported distributions, install the dependencies manually and use
`--no-deps`.

> [!WARNING]
>
> A renderer-free build (`--without-webengine` or `-DWITH_WEBENGINE=OFF`)
> cannot display message contents. It is an incomplete mail client: the
> installer warns about it and ends with "Incomplete installation: message
> viewing is unavailable."

## Options

Run `./install.sh --help` for the same list.

| Option                | Effect                                                                                                                                                      |
| --------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `--check-deps`        | Check the installer-listed packages without installing or building; exit nonzero if any are missing. Cannot be combined with `--no-deps` or `--build-only`. |
| `--no-deps`           | Skip dependency checks and package installation.                                                                                                            |
| `--build-only`        | Build without installing the application. Missing dependencies may still be installed; combine with `--no-deps` to avoid that.                              |
| `--prefix PATH`       | Install to `PATH` instead of `$HOME/.local`. The path must be absolute.                                                                                     |
| `--build-dir PATH`    | Use `PATH` as the build directory instead of `build/` in the repository.                                                                                    |
| `--with-webengine`    | Require Qt 6 WebEngineWidgets for the message reader. This is the default.                                                                                  |
| `--without-webengine` | ![Limitation][limitation] Build without message viewing and skip the WebEngine package. See the warning above.                                              |
| `--keep-legacy`       | Leave Trojitá and Plasma Mail installations and mail handler settings unchanged.                                                                            |
| `--no-apparmor`       | Do not install the [renderer sandbox profile](#renderer-sandbox-on-ubuntu); the installer warns instead.                                                    |
| `--help`, `-h`        | Show the option summary and exit.                                                                                                                           |

For example:

```bash
./install.sh --prefix "$HOME/apps/plasma-impresario" --build-dir "$HOME/plasma-impresario-build"
```

> [!TIP]
>
> The installer reconfigures its build directory for a release build without
> tests. Use `--build-dir` to keep it apart from a `build/` directory that you
> use for development and CTest.

<details>
<summary>Environment variables</summary>

| Variable                                                            | Effect                                                                                                                                                                                        |
| ------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `PREFIX`                                                            | Default installation prefix; `--prefix` overrides it.                                                                                                                                         |
| `BUILD_DIR`                                                         | Default build directory; `--build-dir` overrides it.                                                                                                                                          |
| `WITH_WEBENGINE`                                                    | `true` (default) or `auto` builds the message reader, `false` leaves it out, and any other value stops the installer. The WebEngine options override it.                                      |
| `INSTALL_DEPS`                                                      | Any value other than `true` skips dependency handling, like `--no-deps`.                                                                                                                      |
| `CMAKE_BUILD_PARALLEL_LEVEL`                                        | Number of parallel build jobs; defaults to `nproc`, then `getconf _NPROCESSORS_ONLN`, else `2`.                                                                                               |
| `CONVERT_LEGACY`                                                    | Any value other than `true` skips legacy conversion, like `--keep-legacy`.                                                                                                                    |
| `LEGACY_PREFIXES`                                                   | Colon-separated absolute prefixes searched for older installations; defaults to `/usr/local:$HOME/.local`. An empty value turns the search off. Relative entries, `/` and `/usr` are skipped. |
| `PLASMA_IMPRESARIO_OS_RELEASE`                                      | Alternate os-release file. The older `PLASMA_MAIL_OS_RELEASE` name is also supported.                                                                                                         |
| `INSTALL_APPARMOR`                                                  | Any value other than `true` skips the AppArmor profile, like `--no-apparmor`.                                                                                                                 |
| `PLASMA_IMPRESARIO_USERNS_SYSCTL`, `PLASMA_IMPRESARIO_APPARMOR_DIR` | Alternate restriction setting and profile directory, for tests; default `/proc/sys/kernel/apparmor_restrict_unprivileged_userns` and `/etc/apparmor.d`.                                       |

</details>

## Supported platforms

Plasma Impresario is a KDE Plasma application for Linux. Other desktops and
operating systems are outside the [product scope](philosophy/scope.md), and no
Flatpak, Snap or distribution package is published; build from source with the
installer.

| Platform                                    | Status                                                                                     | Notes                                                                                                                                                                                                                                                                               |
| ------------------------------------------- | ------------------------------------------------------------------------------------------ | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| KDE Plasma 6 on Wayland, Linux x86_64       | ![Verified][verified] build and install; ![Needs verification][needs-verification] session | The release target. Built, tested and installed on CachyOS; use in a real Plasma session is checked in M14 ([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319)).                                                                                                 |
| Linux aarch64                               | ![Verified][verified] build and tests                                                      | The full test suite runs offscreen in the headless Fedora 44 [dev container](../CONTRIBUTING.md#building-outside-plasma). No desktop session has been tried.                                                                                                                        |
| Arch, Debian and Ubuntu, Fedora, openSUSE   | ![Needs verification][needs-verification]                                                  | The installer has a package list for each; see [requirements by distribution](#requirements-by-distribution).                                                                                                                                                                       |
| Ubuntu 24.04 and later                      | ![Needs verification][needs-verification]                                                  | These releases restrict unprivileged user namespaces, which the QtWebEngine renderer sandbox uses; the installer adds a [profile](#renderer-sandbox-on-ubuntu) for them. Untried on Ubuntu; checked in M14 ([#512](https://github.com/mikepadiernos/plasma-impresario/issues/512)). |
| KDE Plasma 6 on X11                         | ![Limitation][limitation]                                                                  | Not a release target. It may work, but problems specific to X11 are not fixed.                                                                                                                                                                                                      |
| KDE Plasma 5 and earlier                    | ![Unsupported][unsupported]                                                                | The build needs Qt 6 and KDE Frameworks 6.                                                                                                                                                                                                                                          |
| Other Linux desktops, such as GNOME or Xfce | ![Unsupported][unsupported]                                                                | Outside the scope. Desktop integration expects Plasma services.                                                                                                                                                                                                                     |
| macOS and Windows                           | ![Unsupported][unsupported]                                                                | macOS serves only as a host for the dev container. The inherited Windows installer files in `packaging/` are not maintained.                                                                                                                                                        |

The [compatibility baseline](philosophy/compatibility.md) records the exact
versions observed and what each check covered.

### Renderer sandbox on Ubuntu

The message reader runs web content in QtWebEngine's sandboxed renderer, which
needs unprivileged user namespaces. Ubuntu 24.04 and later allow them only to
programs with an AppArmor profile, which the system turns on with
`kernel.apparmor_restrict_unprivileged_userns = 1`.

When `/proc/sys/kernel/apparmor_restrict_unprivileged_userns` reads `1`, the
installer writes `/etc/apparmor.d/plasma-impresario` for the installed binary
and loads it with `apparmor_parser`, using `sudo`. Like the distribution's
profiles for browsers and for `QtWebEngineProcess`, it allows user namespaces
and confines nothing else. The template is
[`packaging/apparmor/plasma-impresario.in`](../packaging/apparmor/plasma-impresario.in).
If the distribution has no `/etc/apparmor.d/QtWebEngineProcess` profile, the
installer also warns that its AppArmor profiles may be too old for the
renderer's helper process.

The installer never turns the sandbox off. If it cannot install the profile,
because `apparmor_parser` is missing, `--no-apparmor` was given, the template
cannot be read or the prefix contains characters that AppArmor treats as
patterns, it prints a warning and the installation continues.

> [!CAUTION]
>
> This step has only been tested with mock commands, not on Ubuntu; that check
> is [#512](https://github.com/mikepadiernos/plasma-impresario/issues/512). Do
> not work around a failing sandbox with `QTWEBENGINE_DISABLE_SANDBOX` or
> `--no-sandbox`: they remove the renderer's isolation from untrusted mail.

The profile is not in the install manifest. To remove it:

```bash
sudo apparmor_parser -R /etc/apparmor.d/plasma-impresario
sudo rm /etc/apparmor.d/plasma-impresario
```

## Requirements by distribution

CMake needs Qt 6.7.0 or later and KDE Frameworks and ECM 6.26.0 or later. The
[compatibility baseline](philosophy/compatibility.md) records the verified
environment and the other CMake-level dependencies.

| Family        | `ID` or `ID_LIKE` values                         | Package manager                                     | WebEngine package            | Status                                                                                              |
| ------------- | ------------------------------------------------ | --------------------------------------------------- | ---------------------------- | --------------------------------------------------------------------------------------------------- |
| Arch          | `arch`, `cachyos`, `manjaro`                     | The first found of `pacman`, `paru`, `yay`, `pamac` | `qt6-webengine`              | ![Verified][verified] CachyOS with `pacman`; ![Needs verification][needs-verification] the others   |
| Debian/Ubuntu | `debian`, `ubuntu`                               | `apt-get`                                           | `qt6-webengine-dev`          | ![Needs verification][needs-verification]                                                           |
| Fedora/RHEL   | `fedora`, `rhel`, `centos`, `rocky`, `almalinux` | `dnf`                                               | `qt6-qtwebengine-devel`      | ![Needs verification][needs-verification] installer; the headless dev container builds on Fedora 44 |
| openSUSE/SUSE | `opensuse*`, `suse`, `sles`                      | `zypper`                                            | `qt6-webenginewidgets-devel` | ![Needs verification][needs-verification]                                                           |

> [!WARNING]
>
> On Arch-family systems, installing missing packages runs `pacman -Syu` (or
> `paru`/`yay -Syu`), which also upgrades the system; `pamac` runs
> `pamac install`. `paru` and `yay` must run as a regular user.

- **Debian and Ubuntu:** the installer runs `apt-get update`, then
  `apt-get install -y --no-install-recommends` with
  `DEBIAN_FRONTEND=noninteractive`. Ubuntu 24.04 ships KDE Frameworks older
  than the 6.26.0 minimum, so CMake stops there at configuration; see
  [M11 renderer sandbox check](TODO.md#m11-renderer-sandbox-check-moved-to-m14).
- **Fedora and openSUSE:** `dnf install -y` and `zypper install -y`.
- **Optional packages:** with `pacman`, optional integration packages that are
  neither installed nor found in the configured repositories are skipped with
  a warning. With `paru`, `yay` and `pamac`, the same packages are required.
- **What the check covers:** package names only. It does not verify versions
  or CMake-only requirements, so CMake can still fail after a successful
  check.

> [!NOTE]
>
> Nextcloud accounts from **System Settings › Online Accounts** need KDE
> Online Accounts at build time (`kaccounts-integration` on Arch,
> `kaccounts-integration-qt6-devel` on Fedora). The installer does not install
> it; CMake uses it when found (`-DWITH_KACCOUNTS=AUTO`, the default), and
> `-DWITH_KACCOUNTS=OFF` leaves it out. Nextcloud accounts connected in
> **Settings › Integrations › Nextcloud** work without it. See
> [Nextcloud files and share links](CAVEATS.md#nextcloud-files-and-share-links).

<details>
<summary>Packages checked for each package manager</summary>

The WebEngine package from the table above is added unless `--without-webengine`
is used.

| Package manager        | Packages                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                  |
| ---------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `pacman`               | `base-devel` `cmake` `ninja` `pkgconf` `extra-cmake-modules` `qt6-base` `qt6-declarative` `qt6-svg` `qt6-tools` `qt6-5compat` `kitemmodels` `kcolorscheme` `kconfig` `kcoreaddons` `ki18n` `kio` `kwidgetsaddons` `kwindowsystem`; optional when available: `mimetic` `gpgme` `gpgmepp` `qgpgme` `qtkeychain-qt6` `kdoctools` `sonnet` `knotifications` `akonadi` `akonadi-contacts`                                                                                                                                      |
| `paru`, `yay`, `pamac` | The `pacman` list, with the optional packages required                                                                                                                                                                                                                                                                                                                                                                                                                                                                    |
| `apt-get`              | `build-essential` `cmake` `ninja-build` `pkg-config` `extra-cmake-modules` `qt6-base-dev` `qt6-declarative-dev` `qt6-base-private-dev` `qt6-tools-dev` `qt6-tools-dev-tools` `qt6-svg-dev` `qt6-5compat-dev` `libqt6sql6-dev` `libqt6dbus6-dev` `libkf6itemmodels-dev` `libkf6colorscheme-dev` `libkf6config-dev` `libkf6coreaddons-dev` `libkf6i18n-dev` `libkf6kio-dev` `libkf6widgetsaddons-dev` `libkf6windowsystem-dev` `libkf6sonnet-dev` `libkf6notifications-dev` `libkf6akonadicore-dev` `libkf6akonadimime-dev` |
| `dnf`                  | `gcc-c++` `cmake` `ninja-build` `make` `pkgconf-pkg-config` `extra-cmake-modules` `qt6-qtbase-devel` `qt6-qtdeclarative-devel` `qt6-qtsvg-devel` `qt6-qttools-devel` `qt6-qt5compat-devel` `kf6-kitemmodels-devel` `kf6-kcolorscheme-devel` `kf6-kconfig-devel` `kf6-kcoreaddons-devel` `kf6-ki18n-devel` `kf6-kio-devel` `kf6-kwidgetsaddons-devel` `kf6-kwindowsystem-devel` `kf6-sonnet-devel` `kf6-knotifications-devel` `kf6-akonadi-devel`                                                                          |
| `zypper`               | `gcc-c++` `cmake` `ninja` `pkg-config` `extra-cmake-modules` `libqt6-qtbase-common-devel` `libqt6-qtdeclarative-devel` `libQt6Svg6-devel` `qt6-tools-devel` `libqt6-qt5compat-devel` `kitemmodels-devel` `kf6-kcolorscheme-devel` `kf6-kconfig-devel` `kf6-kcoreaddons-devel` `kf6-ki18n-devel` `kf6-kio-devel` `kf6-kwidgetsaddons-devel` `kf6-kwindowsystem-devel` `sonnet-devel` `kf6-knotifications-devel` `akonadi-devel`                                                                                            |

Only the `pacman` names have been tried; the other lists match `install.sh` but
have not been run on their distributions.

</details>

## What gets installed

Paths are relative to the prefix.

| File                                                                    | Purpose                                                                                                                                             |
| ----------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------- |
| `bin/plasma-impresario`                                                 | The application                                                                                                                                     |
| `bin/trojita`                                                           | Compatibility alias (a symbolic link on Linux)                                                                                                      |
| `share/applications/io.github.mikepadiernos.plasma_impresario.desktop`  | Application-menu launcher                                                                                                                           |
| `share/applications/org.kde.trojita.desktop`                            | Hidden compatibility launcher                                                                                                                       |
| `share/metainfo/io.github.mikepadiernos.plasma_impresario.metainfo.xml` | AppStream metadata                                                                                                                                  |
| `share/icons/hicolor/…`                                                 | Application icons: `plasma-impresario.svg`, `io.github.mikepadiernos.plasma_impresario.svg` and `trojita.svg` (scalable), and `trojita.png` (32x32) |
| `lib/libtrojita_plugins.so`                                             | Shared plugin library for password storage, address books and spelling                                                                              |
| `bin/be.contacts`                                                       | Address book editor of the built-in address book plugin                                                                                             |
| `share/knotifications6/plasma-impresario.notifyrc`                      | Notification events, when built with KNotifications                                                                                                 |
| `share/krunner/dbusplugins/plasma-runner-plasma-impresario.desktop`     | Plasma Search provider, when built with D-Bus                                                                                                       |
| `share/plasma/plasmoids/io.github.mikepadiernos.plasma_impresario.*`    | Status and ticker Plasma widgets, with their QML module                                                                                             |
| `share/locale/…`                                                        | Translations                                                                                                                                        |
| `share/man/man1/trojita.1` and the KDE handbook                         | Historical Trojitá documentation from [`docs/old`](old/README.md)                                                                                   |

Optional files appear only when their dependency was found at configure time;
the CMake feature summary lists which. The handbook is installed only when KF6
DocTools is available.

At install time, CMake also:

- rewrites `Exec` and `TryExec` in both launchers to the absolute path of the
  installed binary, so they work when the prefix is not on `PATH`; it warns
  if a launcher is missing;
- refreshes the hicolor icon cache with
  `gtk-update-icon-cache --force --ignore-theme-index`, which also creates the
  cache in a new prefix. Without the tool, it warns "Icon cache in … may be
  stale".

## Updating Plasma Impresario

Update the checkout and run the installer again with the same options:

```bash
git pull
./install.sh
```

The installer reconfigures and rebuilds its build directory, then installs
over the previous files. Settings, accounts, stored passwords, the cache and
local mail are kept; quit Plasma Impresario first so the new binary starts
cleanly.

A build directory made for another checkout path or generator is reset
automatically. If CMake still fails on a stale cache after a large update,
remove the installer's build directory (`build/` by default) and run the
installer again.

There are no release versions yet: `main` is the only line that receives fixes,
as described in the [security policy](../SECURITY.md#supported-versions).

## Upgrading from Trojitá or Plasma Mail

Plasma Impresario reads Trojitá's settings, cache, and stored mail in place, so
accounts and preferences need no migration. After installing, the installer
replaces older installations:

- **Older prefixes.** It searches `/usr/local` and `~/.local`, or
  `LEGACY_PREFIXES`, but never `/` or `/usr`, which the package manager owns.
  A prefix is converted when its `bin/trojita` is a regular file rather than a
  link, it is not the installation prefix, and it has no
  `bin/plasma-impresario`. The installer removes its Trojitá files (launcher,
  metadata, icons, plugins, `be.contacts`, translations, handbook and man
  page), turns its `bin/trojita` into a link to the new `plasma-impresario`,
  so scripts and launchers that call `trojita` keep working, and runs
  `update-desktop-database` there.
- **Obsolete metadata.** `share/metainfo/org.kde.trojita.appdata.xml` is
  removed from the installation prefix.
- **Mail handler.** Where `mimeapps.list` or `kde-mimeapps.list` in
  `$XDG_CONFIG_HOME`, or `~/.local/share/applications/mimeapps.list`, chose
  Trojitá or Plasma Mail, for example as the default mail client, it now
  chooses Plasma Impresario. Only files owned by the user running the
  installer are changed, and `kbuildsycoca6` runs afterwards.

Panel entries pinned to the old launcher keep working through the hidden
compatibility launcher. A protected prefix requests administrator privileges;
if conversion fails, the installer prints a warning and leaves the files in
place. An upstream Trojitá built from source into one of these prefixes is also
replaced; use `--keep-legacy` to keep it.

## Where data is stored

Plasma Impresario keeps Trojitá's `flaska.net/trojita` locations so that
existing data keeps working. `PROFILE` stands for the name given with
`--profile`.

| Data                                                                          | Location                                                                |
| ----------------------------------------------------------------------------- | ----------------------------------------------------------------------- |
| Accounts and most settings                                                    | `~/.config/flaska.net/trojita.conf`, or `trojita-PROFILE.conf`          |
| Passwords with the cleartext plugin                                           | The same settings file                                                  |
| Passwords with the QtKeychain plugin                                          | KWallet or the Secret Service, through QtKeychain                       |
| Newer options shared by all profiles, such as quick search and saved searches | `~/.config/plasma-impresariorc`                                         |
| Window and panel state, saved-search folders and search history               | `trojitastaterc` in the KDE state directory, normally `~/.local/state/` |
| Message cache, offline search index, autosaved drafts and connection log      | `~/.cache/flaska.net/trojita/`, or its `PROFILE/` subfolder             |
| Copies of opened and fetched attachments                                      | `Opened Attachments/` and `Fetched Attachments/` in the cache folder    |
| Local mail of POP3 and JMAP accounts                                          | `~/.local/share/flaska.net/trojita/local-mail/`                         |

The cache can be deleted while the application is closed; it is downloaded
again from the server. Local mail cannot: POP3 servers usually keep no copy, so
back it up. Cache and local-mail folders are readable only by their owner; see
[local data](CAVEATS.md#local-data-and-opened-attachments).

A planned `pass` plugin would keep passwords in the user's password store,
`~/.password-store` or `PASSWORD_STORE_DIR`
([#533](https://github.com/mikepadiernos/plasma-impresario/issues/533), M13,
![Backlog][backlog]); see
[password store](integrations/kde-plasma.md#password-store).

## Uninstalling

CMake records the files it installed in the build directory. With the default
prefix and build directory:

```bash
xargs -d '\n' rm -f < build/install_manifest.txt
rm -f ~/.local/bin/trojita
```

The `bin/trojita` compatibility link is created by an install script, so the
manifest does not list it. Add `sudo` for a protected prefix. If the installer
added the [renderer sandbox profile](#renderer-sandbox-on-ubuntu), remove it as
shown there.

Then remove the files in [where data is stored](#where-data-is-stored) to
delete settings and mail. Removing the accounts in the settings first also
deletes their stored passwords; otherwise remove them with KWallet Manager.
Run `kbuildsycoca6` or log out and back in if the launcher remains in the
application menu.

## Launch and troubleshooting

Start Plasma Impresario from the application menu or run `plasma-impresario`.
The installer's error messages are quoted below; each one stops the installer
with exit status 1 unless it is marked as a warning.

<details open>
<summary>Installer messages</summary>

| Message                                                                                                | What to do                                                                                                                                                                                                                                        |
| ------------------------------------------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| "Unknown option", "--prefix requires a path" or "--build-dir requires a path"                          | Check the spelling against [options](#options), and give `--prefix` and `--build-dir` a value.                                                                                                                                                    |
| "The installation prefix must be an absolute path."                                                    | Use a path that starts with `/`, such as `"$HOME/apps/plasma-impresario"`.                                                                                                                                                                        |
| "--check-deps cannot be combined with --no-deps or --build-only."                                      | Run `--check-deps` on its own.                                                                                                                                                                                                                    |
| "Invalid WITH_WEBENGINE value"                                                                         | Set `WITH_WEBENGINE` to `true`, `auto` or `false`, or unset it.                                                                                                                                                                                   |
| "Unsupported distribution", "Cannot identify the distribution" or "No supported package manager found" | Install the dependencies manually and run `./install.sh --no-deps`.                                                                                                                                                                               |
| "Root privileges or sudo are required"                                                                 | Install `sudo`, run as root, or install the missing packages yourself and use `--no-deps`.                                                                                                                                                        |
| "paru must be run as a regular user" (or `yay`)                                                        | Run the installer without `sudo`.                                                                                                                                                                                                                 |
| "Missing required build tools: cmake ninja."                                                           | Install CMake and Ninja, or run the installer without `--no-deps` so it installs them.                                                                                                                                                            |
| "Configuration failed. Fix the CMake error above and run install.sh again."                            | Read the first CMake error. The package check covers names only, not versions or CMake-only requirements, so compare it with the [compatibility baseline](philosophy/compatibility.md) and the [minimum versions](#requirements-by-distribution). |
| "Build failed. Fix the first compiler error above and run install.sh again."                           | Fix the first compiler error, not the ones that follow it. If the compiler was killed, run again with a lower `CMAKE_BUILD_PARALLEL_LEVEL`.                                                                                                       |
| "Resetting stale CMake cache in …"                                                                     | Information only: the build directory came from another checkout or generator, and the installer starts it over.                                                                                                                                  |
| Warning: "Icon cache in … may be stale" or "Could not refresh icon cache"                              | Install `gtk-update-icon-cache` and run `gtk-update-icon-cache --force --ignore-theme-index "$PREFIX/share/icons/hicolor"` with `PREFIX` set to the prefix. Run `kbuildsycoca6`, or log out and back in, if the old icon remains.                 |
| Warning: "could not convert …; remove its Trojita files manually"                                      | Remove the files listed in [upgrading](#upgrading-from-trojitá-or-plasma-mail) from that prefix yourself, or keep it with `--keep-legacy`.                                                                                                        |
| Warning: an AppArmor profile could not be installed                                                    | See [renderer sandbox on Ubuntu](#renderer-sandbox-on-ubuntu): install `apparmor_parser`, run again without `--no-apparmor`, or install to a prefix without AppArmor pattern characters. Keep the sandbox on.                                     |

</details>

| Problem                                                | What to do                                                                                                                                                                                                                                                        |
| ------------------------------------------------------ | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `plasma-impresario` is not found on the command line   | Add `$HOME/.local/bin` (or `PREFIX/bin`) to `PATH`. The application-menu launcher does not depend on it.                                                                                                                                                          |
| The launcher is missing with a custom prefix           | Plasma must search the prefix's `share` directory through `XDG_DATA_HOME` or `XDG_DATA_DIRS`. Configure the session environment before logging in, or use the default prefix.                                                                                     |
| The application menu still shows the old launcher      | Run `kbuildsycoca6`, or log out and back in.                                                                                                                                                                                                                      |
| Messages do not display                                | The build is renderer-free. Rebuild with the default `--with-webengine`.                                                                                                                                                                                          |
| Messages do not display on Ubuntu 24.04 or later       | The renderer sandbox may lack its AppArmor profile. Check that `/etc/apparmor.d/plasma-impresario` names the installed binary, run the installer again without `--no-apparmor`, and see the [renderer sandbox](#renderer-sandbox-on-ubuntu). Keep the sandbox on. |
| The handbook or man page describes Trojitá             | Both come from the historical [`docs/old`](old/README.md) archive and may describe old behavior.                                                                                                                                                                  |
| The password is asked for at every start               | Check the password plugin in the general settings. QtKeychain, the default for new profiles, needs `qtkeychain-qt6` at build time and KWallet or the Secret Service running in the session.                                                                       |
| An account fails to connect or behaves oddly           | Start with `plasma-impresario --log-to-disk` and reproduce the problem. The log is written to `trojita-connection-log` in the cache folder. It can contain mail and personal data; delete it afterwards and redact it before sharing.                             |
| A certificate warning appears                          | Reject it unless the provider confirms the certificate; see [safe operating guidance](CAVEATS.md#safe-operating-guidance).                                                                                                                                        |
| **Connect…** for Nextcloud is disabled                 | Nextcloud app passwords are kept only in encrypted password storage. Choose QtKeychain as the password plugin in the general settings, with KWallet or the Secret Service running.                                                                                |
| Nextcloud accounts from System Settings are not listed | The build has no KDE Online Accounts support; see the note under [requirements](#requirements-by-distribution), or connect the server in **Settings › Integrations › Nextcloud**.                                                                                 |
| The theme or layout looks wrong after a change         | Start with `plasma-impresario --reset-appearance`, or `--no-workspace-appearance` to skip workspace overrides.                                                                                                                                                    |
| A clean configuration is needed to compare             | Start with `plasma-impresario --profile test`. The profile has its own accounts, settings file and cache; only `plasma-impresariorc` is shared.                                                                                                                   |

## Security

Report vulnerabilities privately as described in the
[security policy](../SECURITY.md). The
[security summary](CAVEATS.md#security-and-data-protection) lists how
connections, credentials, message content and cached data are protected today,
and what is not yet protected.

## Development checks

For a separate development build, use the
[manual build commands](../README.md#build-and-run). Installer checks use mock
commands rather than installing packages:

```bash
bash tests/test_install.sh
```

After installing to a temporary prefix, check the installed binary, launchers,
metadata and icons:

```bash
python3 tests/test_installed_identity.py "$PREFIX" share
```

On hosts without Plasma, use the headless dev container described in
[building outside Plasma](../CONTRIBUTING.md#building-outside-plasma).

The [compatibility baseline](philosophy/compatibility.md) records tested
environments and reproducible component checks. The live tests against
disposable IMAP, POP3, JMAP and Nextcloud servers are described in
[end-to-end coverage](e2e-coverage.md#how-to-run). Live account and desktop
workflows remain subject to
[pending verification](TODO.md#pending-verification).

[backlog]: https://img.shields.io/badge/Backlog-6e7781
[limitation]: https://img.shields.io/badge/Limitation-bc4c00
[needs-verification]: https://img.shields.io/badge/Needs_verification-0969da
[unsupported]: https://img.shields.io/badge/Unsupported-6e7781
[verified]: https://img.shields.io/badge/Verified-1a7f37
