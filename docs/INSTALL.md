# Installation and builds

**[Documentation hub](README.md)** · **[Application](../README.md)** ·
**[Features](FEATURES.md)** · **[Roadmap](ROADMAP.md)** ·
**[Caveats](CAVEATS.md)** · **[Compatibility](philosophy/compatibility.md)** ·
**[Security](../SECURITY.md)** · **[Contributing](../CONTRIBUTING.md)**

![Installer: install.sh][badge-installer]
![Default prefix: ~/.local][badge-prefix] ![Build: RelWithDebInfo][badge-build]
![Distributions: Arch, Fedora, Debian, openSUSE][badge-distros]

This guide is the source of truth for `install.sh`: what it does, its options,
the distributions it knows, the files it installs and how to fix what goes
wrong. Checked against `install.sh` and `CMakeLists.txt` as of 2026-11-30.

**Legend:** ![Verified][verified] tried and working ·
![Needs verification][needs-verification] implemented, not yet tried there ·
![Limitation][limitation] works with a known gap · ![Unsupported][unsupported]
outside the product scope · ![New][new] changed in the 2026-11-30 installer
rewrite · ![Backlog][backlog] project board status

## Contents

- [Quick start](#quick-start)
- [How the installer works](#how-the-installer-works)
- [Options](#options)
  - [Environment variables](#environment-variables)
  - [Changes from the earlier installer](#changes-from-the-earlier-installer)
- [Supported platforms](#supported-platforms)
  - [Renderer sandbox on Ubuntu](#renderer-sandbox-on-ubuntu)
- [Requirements by distribution](#requirements-by-distribution)
- [Optional features](#optional-features)
- [What gets installed](#what-gets-installed)
- [Updating Plasma Impresario](#updating-plasma-impresario)
- [Upgrading from Trojitá or Plasma Mail](#upgrading-from-trojitá-or-plasma-mail)
- [Where data is stored](#where-data-is-stored)
- [Uninstalling](#uninstalling)
- [Launch and troubleshooting](#launch-and-troubleshooting)
- [Security](#security)
- [Development checks](#development-checks)

## Quick start

```bash
git clone https://github.com/mikepadiernos/plasma-impresario.git
cd plasma-impresario
./install.sh --install-deps --default
```

That installs the distribution packages, builds Plasma Impresario, installs it
for the current user under `~/.local` and makes it the default mail client.
Every part is optional:

| Command                       | What it does                                                                       |
| ----------------------------- | ---------------------------------------------------------------------------------- |
| `./install.sh`                | Build and install for the current user under `~/.local`; no root needed            |
| `./install.sh --deps`         | Print the packages to install on this distribution, then stop                      |
| `./install.sh --install-deps` | Install missing packages with the distribution's package manager first (uses sudo) |
| `./install.sh --check`        | Configure only: report missing dependencies and which optional features build      |
| `./install.sh --default`      | Also open `mailto:` and `mid:` links in Plasma Impresario                          |
| `./install.sh --system`       | Install under `/usr/local`, using sudo                                             |
| `./install.sh --uninstall`    | Remove the installation; settings, stored passwords, the cache and local mail stay |
| `./install.sh --help`         | List every option                                                                  |

> [!TIP]
>
> Run `./install.sh --check` first on a new machine. It configures the build
> without compiling and lists, feature by feature, what the build will include
> and which package adds what is missing.

## How the installer works

The installer is re-runnable: each run rebuilds only what changed, and
`--uninstall` removes exactly what the install wrote. It stops at the first step
that fails and explains how to continue.

1. **Reads the options.** The modes `--check`, `--build-only`, `--deps` and
   `--uninstall` exclude each other. A relative `--prefix` or `--build-dir` is
   taken relative to the current directory.
2. **Installs packages**, only with `--install-deps`. It identifies the
   distribution from `ID` and `ID_LIKE` in `/etc/os-release`, installs the
   missing required packages and the optional ones the configured repositories
   offer, and warns about optional packages it cannot find.
3. **Checks the build tools.** CMake (at least the version `CMakeLists.txt`
   declares), Ninja and a C++ compiler must be on `PATH`.
4. **Prepares the build tree**, `build-install/` by default. A tree that
   installed to another prefix is refused, so an older install is never
   orphaned. A cache made for another checkout or generator is reset with a
   warning. `--clean` starts from scratch but keeps the install record.
5. **Configures** with Ninja: `RelWithDebInfo` (`Debug` with `--debug`),
   `BUILD_TESTING=OFF`, `CMAKE_INSTALL_LIBDIR=lib`, an RPATH of `PREFIX/lib`,
   `WITH_WEBENGINE` and any `-D` settings given. On failure it names the missing
   or outdated packages and the command that installs them. On Arch derivatives,
   if Homebrew Qt lacks Core5Compat and the distribution's Qt packages are
   installed, it retries with the distribution's Qt and CMake prefix unless an
   explicit Qt, prefix, or toolchain override is set.
6. **Reports the build:** distribution, compiler, CMake, Qt and Frameworks
   versions, each [optional feature](#optional-features) as on or off with the
   reason, and whether the optional runtime tools `gpg` and `clamd` are present.
   `--check` stops here.
7. **Builds** with one job per CPU core, capped at about 1.5 GiB of available
   memory per job. Progress is shown on one line; the full output goes to
   `build-install/install-logs/`. If the compiler runs out of memory, the build
   is retried once with a single job. `--build-only` stops here.
8. **Installs to the prefix**, using sudo only when the prefix, or its nearest
   existing parent, is not writable, then refreshes the desktop database and the
   KDE service cache.
9. **Adds a renderer sandbox profile** for AppArmor where the system restricts
   unprivileged user namespaces; see
   [renderer sandbox on Ubuntu](#renderer-sandbox-on-ubuntu).
10. **Replaces Trojitá and Plasma Mail installations** and their mail handler
    associations, unless `--keep-legacy` is given; see
    [upgrading](#upgrading-from-trojitá-or-plasma-mail).
11. **Sets the default mail client** with `--default`, then prints a summary:
    the installed version, the commands, the Plasma widgets, the current mail
    client and whether `PREFIX/bin` is on `PATH`.

```mermaid
flowchart TD
    A["./install.sh"] --> B{"Mode"}
    B -->|"--deps"| P["Print the packages and stop"]
    B -->|"--uninstall"| U["Remove the manifest's files, links, profile and handler"]
    B -->|"install, --check, --build-only"| D{"--install-deps?"}
    D -->|yes| E["Install missing packages"]
    D -->|no| F
    E --> F["Check CMake, Ninja and the compiler"]
    F --> G["Prepare the build tree"]
    G --> H["Configure"]
    H -->|fails| X["Name missing packages and stop"]
    H --> R["Report toolchain and features"]
    R --> C{"--check?"}
    C -->|yes| S1["Stop"]
    C -->|no| I["Build, retrying with one job on out of memory"]
    I --> J{"--build-only?"}
    J -->|yes| S2["Stop"]
    J -->|no| K["Install and refresh desktop caches"]
    K --> L["AppArmor profile, where needed"]
    L --> M["Convert legacy installs and handlers"]
    M --> N["--default: set the mail client"]
    N --> O["Summary"]
```

> [!WARNING]
>
> A renderer-free build (`--without-webengine` or `-DWITH_WEBENGINE=OFF`) cannot
> display message contents. It is an incomplete mail client: the installer warns
> while configuring and ends with "Incomplete installation: message viewing is
> unavailable."

## Options

Run `./install.sh --help` for the same list.

| Where to install | Effect                                                           |
| ---------------- | ---------------------------------------------------------------- |
| `--user`         | Install under `~/.local`. The default; needs no root.            |
| `--system`       | Install under `/usr/local`, using sudo.                          |
| `--prefix DIR`   | Install under `DIR`, using sudo only when `DIR` is not writable. |

| Desktop integration | Effect                                                                                                                                                   |
| ------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `--default`         | ![New][new] Make Plasma Impresario the default handler for `mailto:` and `mid:` links for the current user, through `xdg-mime`. `--uninstall` undoes it. |
| `--keep-legacy`     | Leave Trojitá and Plasma Mail installations and the mail handlers that point at them unchanged.                                                          |
| `--no-apparmor`     | Do not install the [renderer sandbox profile](#renderer-sandbox-on-ubuntu); the installer warns instead.                                                 |

| Build                 | Effect                                                                                                                                                                       |
| --------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `--install-deps`      | ![New][new] Install the build and optional packages with the distribution's package manager first, using sudo. Off by default.                                               |
| `--with-webengine`    | Build the message reader with Qt WebEngine. The default.                                                                                                                     |
| `--without-webengine` | ![Limitation][limitation] Build without message viewing and skip the WebEngine package. See the warning above.                                                               |
| `--debug`             | ![New][new] Build with `CMAKE_BUILD_TYPE=Debug` instead of `RelWithDebInfo`.                                                                                                 |
| `--jobs N`, `-j N`    | ![New][new] Compile with `N` parallel jobs. The default is `CMAKE_BUILD_PARALLEL_LEVEL`, else one per CPU core, capped at about 1.5 GiB of available memory per job.         |
| `--clean`             | ![New][new] Delete the build tree and build from scratch. The record of installed files is kept, so `--uninstall` still works. Refuses a directory that is not a build tree. |
| `--build-dir DIR`     | Use `DIR` as the build tree instead of `build-install/` in the checkout.                                                                                                     |
| `-DNAME=VALUE`        | ![New][new] Pass a setting to CMake, such as `-DWITH_KACCOUNTS=OFF`.                                                                                                         |

| Mode           | Effect                                                                                                                                                                                                                             |
| -------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `--check`      | ![New][new] Configure only: report missing dependencies, the toolchain and which optional features the build will include. Exits nonzero when configuring fails.                                                                   |
| `--build-only` | Configure and build, but do not install.                                                                                                                                                                                           |
| `--deps`       | ![New][new] Print the build and optional packages for this distribution, with the command that installs them, and exit.                                                                                                            |
| `--uninstall`  | ![New][new] Remove what this build tree installed, the compatibility links and AppArmor profile the installer added, the default mail client association and the autostart entry the app wrote. See [uninstalling](#uninstalling). |
| `-h`, `--help` | Show the option summary and exit.                                                                                                                                                                                                  |

For example, to keep the installation and its build tree out of the checkout:

```bash
./install.sh --prefix "$HOME/apps/plasma-impresario" --build-dir "$HOME/.cache/plasma-impresario-build"
```

> [!TIP]
>
> The installer's build tree is a release build without tests. It lives in
> `build-install/`, apart from the `build/` directory used for development and
> CTest, so the two never reconfigure each other.

### Environment variables

| Variable                                                            | Effect                                                                                                                                                                                        |
| ------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `PLASMA_IMPRESARIO_BUILD_DIR`                                       | ![New][new] Build tree to use instead of `build-install/`; `--build-dir` overrides it.                                                                                                        |
| `CMAKE_BUILD_PARALLEL_LEVEL`                                        | Default number of compile jobs; `--jobs` overrides it.                                                                                                                                        |
| `WITH_WEBENGINE`                                                    | `true` (default) or `auto` builds the message reader, `false` leaves it out, and any other value stops the installer. The WebEngine options override it.                                      |
| `CONVERT_LEGACY`                                                    | Any value other than `true` skips legacy conversion, like `--keep-legacy`.                                                                                                                    |
| `INSTALL_APPARMOR`                                                  | Any value other than `true` skips the AppArmor profile, like `--no-apparmor`.                                                                                                                 |
| `LEGACY_PREFIXES`                                                   | Colon-separated absolute prefixes searched for older installations; defaults to `/usr/local:$HOME/.local`. An empty value turns the search off. Relative entries, `/` and `/usr` are skipped. |
| `NO_COLOR`                                                          | ![New][new] Turn off coloured output. Output that is not a terminal is never coloured.                                                                                                        |
| `PLASMA_IMPRESARIO_OS_RELEASE`                                      | Alternate os-release file. The older `PLASMA_MAIL_OS_RELEASE` name is also read.                                                                                                              |
| `PLASMA_IMPRESARIO_USERNS_SYSCTL`, `PLASMA_IMPRESARIO_APPARMOR_DIR` | Alternate restriction setting and profile directory, for tests; default `/proc/sys/kernel/apparmor_restrict_unprivileged_userns` and `/etc/apparmor.d`.                                       |

### Changes from the earlier installer

The installer was rewritten on 2026-11-30 after the
[Plasma Opus](integrations/plasma-opus.md) installer, so both apps install the
same way. Scripts that call the old options keep working, with a warning where
the meaning changed.

| Before                                              | Now                                                                                                             |
| --------------------------------------------------- | --------------------------------------------------------------------------------------------------------------- |
| Packages were installed on every run                | Packages are installed only with `--install-deps`; otherwise a failed configure names them                      |
| `--check-deps` checked package names                | `--check` configures and checks versions and features through CMake. `--check-deps` still works, with a warning |
| `--no-deps` skipped package installation            | The default. `--no-deps` is accepted and ignored, with a warning                                                |
| `PREFIX`, `BUILD_DIR` and `INSTALL_DEPS` variables  | `--prefix`, `--build-dir` or `PLASMA_IMPRESARIO_BUILD_DIR`, and `--install-deps`                                |
| Build tree in `build/`                              | Build tree in `build-install/`, apart from the development build                                                |
| Uninstall by hand with `xargs` and the manifest     | `./install.sh --uninstall`; for an install made by the old installer, add `--build-dir build`                   |
| `paru`, `yay` or `pamac`, and `pacman -Syu` on Arch | `pacman -S --needed` only; the system is not upgraded and AUR packages are left to you                          |
| A relative `--prefix` was refused                   | A relative `--prefix` is taken relative to the current directory                                                |
| Default mail client set only by legacy conversion   | `--default` sets it, and `--uninstall` restores KMail where it is installed                                     |

## Supported platforms

Plasma Impresario is a KDE Plasma application for Linux. Other desktops and
operating systems are outside the [product scope](philosophy/scope.md), and no
Flatpak, Snap or distribution package is published; build from source with the
installer.

| Platform                                    | Status                                                                                     | Notes                                                                                                                                                                                                                                                                               |
| ------------------------------------------- | ------------------------------------------------------------------------------------------ | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| KDE Plasma 6 on Wayland, Linux x86_64       | ![Verified][verified] build and install; ![Needs verification][needs-verification] session | The release target. Built, tested and installed on CachyOS; use in a real Plasma session is checked in M14 ([#319](https://github.com/mikepadiernos/plasma-impresario/issues/319)).                                                                                                 |
| Linux aarch64                               | ![Verified][verified] build and tests                                                      | The full test suite and the installer's mock suite run offscreen in the headless Fedora 44 [dev container](../CONTRIBUTING.md#building-outside-plasma). No desktop session has been tried.                                                                                          |
| Arch, Debian and Ubuntu, Fedora, openSUSE   | ![Needs verification][needs-verification]                                                  | The installer maps packages for each; see [requirements by distribution](#requirements-by-distribution).                                                                                                                                                                            |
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
and loads it with `apparmor_parser`, using sudo. Like the distribution's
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
`./install.sh --uninstall` unloads and removes the profile.

> [!CAUTION]
>
> This step has only been tested with mock commands, not on Ubuntu; that check
> is [#512](https://github.com/mikepadiernos/plasma-impresario/issues/512). Do
> not work around a failing sandbox with `QTWEBENGINE_DISABLE_SANDBOX` or
> `--no-sandbox`: they remove the renderer's isolation from untrusted mail.

## Requirements by distribution

CMake needs a C++20 compiler, Qt 6.7.0 or later and KDE Frameworks and ECM
6.26.0 or later. `./install.sh --deps` prints the packages for the machine it
runs on; `--install-deps` installs the missing ones.

| Family        | `ID` or `ID_LIKE` values                                   | Package manager and command                                      | WebEngine package            | Status                                                                                             |
| ------------- | ---------------------------------------------------------- | ---------------------------------------------------------------- | ---------------------------- | -------------------------------------------------------------------------------------------------- |
| Arch          | `arch`, `cachyos`, `manjaro`, `endeavouros`, `garuda`      | `pacman -S --needed`                                             | `qt6-webengine`              | ![Verified][verified] CachyOS package names; ![Needs verification][needs-verification] the rewrite |
| Fedora/RHEL   | `fedora`, `rhel`, `centos`, `rocky`, `almalinux`, `nobara` | `dnf install`                                                    | `qt6-qtwebengine-devel`      | ![Needs verification][needs-verification]; the names match the Fedora 44 dev container             |
| Debian/Ubuntu | `debian`, `ubuntu`, `neon`, `linuxmint`, `pop`             | `apt-get update`, then `apt-get install --no-install-recommends` | `qt6-webengine-dev`          | ![Needs verification][needs-verification]                                                          |
| openSUSE/SUSE | `opensuse*`, `suse`, `sles`                                | `zypper install`                                                 | `qt6-webenginewidgets-devel` | ![Needs verification][needs-verification]                                                          |

- **Confirmation.** The package manager asks before installing anything; the
  installer passes no `--noconfirm` or `-y`.
- **Arch.** The installer does not upgrade the system. If the package databases
  are old, run `sudo pacman -Syu` first. `mimetic` is in the AUR; install it
  with your AUR helper for encrypted and signed mail.
- **Debian and Ubuntu.** Ubuntu 24.04 ships KDE Frameworks older than the 6.26.0
  minimum, so CMake stops there at configuration; see
  [M11 renderer sandbox check](TODO.md#m11-renderer-sandbox-check-moved-to-m14).
- **Optional packages** that are neither installed nor in the configured
  repositories are skipped with a warning; the features they enable stay off.
- **Unmapped packages.** On Debian, the Akonadi and KDE Online Accounts
  development packages are not mapped, and on openSUSE neither are the PIM,
  crypto and QtKeychain ones. `--deps` says "install its development files" for
  them; their names vary between releases.
- **Unknown distributions.** `--deps` lists the components to install by name,
  and `--install-deps` stops with "unsupported distribution".

<details>
<summary>Required packages for each package manager</summary>

These are the lists `./install.sh --deps` prints. The WebEngine package is left
out with `--without-webengine`.

| Package manager | Packages                                                                                                                                                                                                                                                                                                                                                    |
| --------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `pacman`        | `base-devel` `cmake` `ninja` `extra-cmake-modules` `gettext` `pkgconf` `qt6-base` `qt6-5compat` `qt6-svg` `kitemmodels` `kcolorscheme` `kconfig` `kcoreaddons` `ki18n` `kio` `kwidgetsaddons` `kwindowsystem` `qt6-webengine`                                                                                                                               |
| `dnf`           | `gcc-c++` `cmake` `ninja-build` `extra-cmake-modules` `gettext` `pkgconf-pkg-config` `qt6-qtbase-devel` `qt6-qt5compat-devel` `qt6-qtsvg-devel` `kf6-kitemmodels-devel` `kf6-kcolorscheme-devel` `kf6-kconfig-devel` `kf6-kcoreaddons-devel` `kf6-ki18n-devel` `kf6-kio-devel` `kf6-kwidgetsaddons-devel` `kf6-kwindowsystem-devel` `qt6-qtwebengine-devel` |
| `apt-get`       | `build-essential` `cmake` `ninja-build` `extra-cmake-modules` `gettext` `pkg-config` `qt6-base-dev` `qt6-5compat-dev` `qt6-svg-dev` `libkf6itemmodels-dev` `libkf6colorscheme-dev` `libkf6config-dev` `libkf6coreaddons-dev` `libkf6i18n-dev` `libkf6kio-dev` `libkf6widgetsaddons-dev` `libkf6windowsystem-dev` `qt6-webengine-dev`                        |
| `zypper`        | `gcc-c++` `cmake` `ninja` `kf6-extra-cmake-modules` `gettext-tools` `pkgconf` `qt6-base-devel` `qt6-qt5compat-devel` `qt6-svg-devel` `kf6-kitemmodels-devel` `kf6-kcolorscheme-devel` `kf6-kconfig-devel` `kf6-kcoreaddons-devel` `kf6-ki18n-devel` `kf6-kio-devel` `kf6-kwidgetsaddons-devel` `kf6-kwindowsystem-devel` `qt6-webenginewidgets-devel`       |

Only the `pacman` names have been installed on a desktop; the `dnf` names match
the dev container. The others have not been run on their distributions.

</details>

## Optional features

CMake turns each optional feature on when its development files are found. The
installer reports each one after configuring, except the IMAP parser and
compression, which CMake lists in its own feature summary:

| Feature                             | Needs                       | Arch packages                      | Fedora packages                                    | Turn off with                          |
| ----------------------------------- | --------------------------- | ---------------------------------- | -------------------------------------------------- | -------------------------------------- |
| Encrypted and signed mail           | mimetic, GpgME++ and QGpgme | `mimetic` (AUR) `gpgmepp` `qgpgme` | `mimetic-devel` `gpgmepp-devel` `qgpgme-qt6-devel` | `-DWITH_CRYPTO_MESSAGES=OFF`           |
| Passwords in KWallet                | QtKeychain for Qt 6         | `qtkeychain-qt6`                   | `qtkeychain-qt6-devel`                             | `-DWITH_QTKEYCHAIN_PLUGIN=OFF`         |
| Spell checking                      | KF6 Sonnet                  | `sonnet`                           | `kf6-sonnet-devel`                                 | `-DWITH_SONNET_PLUGIN=OFF`             |
| Desktop notifications               | KF6 Notifications           | `knotifications`                   | `kf6-knotifications-devel`                         | `-DWITH_KNOTIFICATIONS=OFF`            |
| Attachment text in search           | KF6 FileMetaData            | `kfilemetadata`                    | `kf6-kfilemetadata-devel`                          | `-DWITH_KFILEMETADATA=OFF`             |
| KDE address book                    | Akonadi Contacts            | `akonadi-contacts`                 | `akonadi-contacts-devel`                           | `-DWITH_AKONADIADDRESSBOOK_PLUGIN=OFF` |
| Calendar in My Day                  | Akonadi Calendar            | `akonadi-calendar`                 | `akonadi-calendar-devel`                           | `-DWITH_AKONADI_CALENDAR=OFF`          |
| Nextcloud from KDE Online Accounts  | KAccounts                   | `kaccounts-integration`            | `kaccounts-integration-qt6-devel`                  | `-DWITH_KACCOUNTS=OFF`                 |
| Plasma widgets                      | Qt Quick and KF6 Service    | `qt6-declarative` `kservice`       | `qt6-qtdeclarative-devel` `kf6-kservice-devel`     | `-DWITH_PLASMA_WIDGETS=OFF`            |
| Handbook                            | KF6 DocTools                | `kdoctools`                        | `kf6-kdoctools-devel`                              | not optional once found                |
| Translations                        | gettext's `msgfmt`          | `gettext`                          | `gettext`                                          | not optional once found                |
| Faster IMAP parsing and compression | Ragel and zlib              | `ragel` `zlib`                     | `ragel` `zlib-devel`                               | `-DWITH_RAGEL=OFF`, `-DWITH_ZLIB=OFF`  |

Two runtime tools are looked up when a feature is used, and the report says
whether they are present: `gpg` (`gnupg`) for OpenPGP keys and `clamd`
(`clamav`) for attachment scanning. KWallet or another Secret Service provider
stores passwords when the QtKeychain feature is built.

> [!NOTE]
>
> Nextcloud accounts connected in **Settings › Integrations › Nextcloud** work
> without KDE Online Accounts; only accounts from **System Settings › Online
> Accounts** need it. See
> [Nextcloud files and share links](CAVEATS.md#nextcloud-files-and-share-links).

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

Optional files appear only when their [feature](#optional-features) was found at
configure time. CMake records every installed file in
`build-install/install_manifest.txt`, which `--uninstall` reads.

At install time, CMake also:

- rewrites `Exec` and `TryExec` in both launchers to the absolute path of the
  installed binary, so they work when the prefix is not on `PATH`, and warns if
  a launcher is missing;
- creates the `bin/trojita` link, which the manifest does not list;
- refreshes the hicolor icon cache with
  `gtk-update-icon-cache --force --ignore-theme-index`, which also creates the
  cache in a new prefix. Without the tool, it warns "Icon cache in … may be
  stale".

Outside the prefix, the installer may write the
[AppArmor profile](#renderer-sandbox-on-ubuntu) and, with `--default`, the
user's `mimeapps.list` entries for `mailto:` and `mid:`.

## Updating Plasma Impresario

Update the checkout and run the installer again with the same options:

```bash
git pull
./install.sh
```

The installer rebuilds what changed and installs over the previous files.
Settings, accounts, stored passwords, the cache and local mail are kept. If
Plasma Impresario is running, the summary asks you to quit and start it again.

A build tree made for another checkout path or generator is reset automatically.
If CMake still fails after a large update, run `./install.sh --clean`.

> [!IMPORTANT]
>
> **Updating from the earlier installer.** Its build tree was `build/`. Run
> `./install.sh --uninstall --build-dir build` once to remove that install, or
> keep using it with `--build-dir build`. Installing from the new
> `build-install/` tree to the same prefix also works; it overwrites the same
> files.

There are no release versions yet: `main` is the only line that receives fixes,
as described in the [security policy](../SECURITY.md#supported-versions).

## Upgrading from Trojitá or Plasma Mail

Plasma Impresario reads Trojitá's settings, cache, and stored mail in place, so
accounts and preferences need no migration. After installing, the installer
replaces older installations:

- **Older prefixes.** It searches `/usr/local` and `~/.local`, or
  `LEGACY_PREFIXES`, but never `/` or `/usr`, which the package manager owns. A
  prefix is converted when its `bin/trojita` is a regular file rather than a
  link, it is not the installation prefix, and it has no
  `bin/plasma-impresario`. The installer removes its Trojitá files (launcher,
  metadata, icons, plugins, `be.contacts`, translations, handbook and man page),
  turns its `bin/trojita` into a link to the new `plasma-impresario`, so scripts
  and launchers that call `trojita` keep working, and refreshes the desktop
  database there.
- **Obsolete metadata.** `share/metainfo/org.kde.trojita.appdata.xml` is removed
  from the installation prefix.
- **Mail handler.** Where `mimeapps.list` or `kde-mimeapps.list` in
  `$XDG_CONFIG_HOME`, or `~/.local/share/applications/mimeapps.list`, chose
  Trojitá or Plasma Mail, for example as the default mail client, it now chooses
  Plasma Impresario. Only files owned by the user running the installer are
  changed, and `kbuildsycoca6` runs afterwards.

Panel entries pinned to the old launcher keep working through the hidden
compatibility launcher. A protected prefix requests administrator privileges; if
conversion fails, the installer prints a warning and leaves the files in place.
An upstream Trojitá built from source into one of these prefixes is also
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

The cache can be deleted while the application is closed; it is downloaded again
from the server. Local mail cannot: POP3 servers usually keep no copy, so back
it up. Cache and local-mail folders are readable only by their owner; see
[local data](CAVEATS.md#local-data-and-opened-attachments).

A planned `pass` plugin would keep passwords in the user's password store,
`~/.password-store` or `PASSWORD_STORE_DIR`
([#533](https://github.com/mikepadiernos/plasma-impresario/issues/533), M13,
![Backlog][backlog]); see
[password store](integrations/kde-plasma.md#password-store).

## Uninstalling

```bash
./install.sh --uninstall
```

The installer removes, using sudo only where the files are not writable:

| What                                | How it is found                                                                                   |
| ----------------------------------- | ------------------------------------------------------------------------------------------------- |
| Every installed file                | The build tree's `install_manifest.txt`, then the empty directories named after the application   |
| The `trojita` compatibility links   | Links in the prefix and in `LEGACY_PREFIXES` that point at the removed binary                     |
| The autostart entry                 | `~/.config/autostart/io.github.mikepadiernos.plasma_impresario.desktop`, only if the app wrote it |
| The AppArmor profile                | `/etc/apparmor.d/plasma-impresario`, only if it names the binary; it is unloaded first            |
| The default mail client association | Restored to KMail when KMail is installed; otherwise the installer asks you to choose a new one   |

It then refreshes the desktop database and the KDE service cache. The prefix
comes from the build tree, so `--prefix` is not needed. Use the same
`--build-dir` as the install, or `--build-dir build` for an install made by the
earlier installer.

Settings, stored passwords, the cache, local mail and the build tree are kept.
To delete them, remove the files in
[where data is stored](#where-data-is-stored) and the `build-install/`
directory. Removing the accounts in the settings first also deletes their stored
passwords; otherwise remove them with KWallet Manager.

## Launch and troubleshooting

Start Plasma Impresario from the application menu or run `plasma-impresario`.
Errors stop the installer with exit status 1; warnings let it continue. Full
logs are in `build-install/install-logs/`.

When the Arch-family Homebrew Qt retry occurs, the first configure log is
preserved as `configure-homebrew.log`; `configure.log` contains the retry. For
an explicit selection, use `-DQt6_DIR=/path/to/Qt6`. CMake retains the selected
Qt in the build cache for later runs.

If an older build tree mixed Homebrew and system libraries, use a new build tree
to discard the cached selections without removing the old install record:

```bash
./install.sh --default --build-dir build-system
```

Use the same `--build-dir build-system` for future upgrades and uninstallation.

<details open>
<summary>Installer messages</summary>

| Message                                                                             | What to do                                                                                                                                                                                                    |
| ----------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| "unknown option", "--prefix needs a directory" or "--jobs needs a positive number"  | Check the spelling against [options](#options) and give the option a value.                                                                                                                                   |
| "--check and --uninstall cannot be combined" (or another pair of modes)             | Run each mode on its own.                                                                                                                                                                                     |
| "invalid WITH_WEBENGINE value"                                                      | Set `WITH_WEBENGINE` to `true`, `auto` or `false`, or unset it.                                                                                                                                               |
| "unsupported distribution" or "no supported package manager found"                  | Install the packages that `./install.sh --deps` lists yourself, then run the installer without `--install-deps`.                                                                                              |
| "root privileges are needed and sudo is not available"                              | Install `sudo`, run as root, or choose a writable `--prefix`.                                                                                                                                                 |
| "installing packages with … failed"                                                 | Fix the package manager's error above it, such as stale databases (`sudo pacman -Syu`) or a missing repository, and run again.                                                                                |
| Warning: "optional packages not in the configured repositories"                     | Those features stay off. Enable the repository that has them, or install them another way, such as `mimetic` from the AUR.                                                                                    |
| "missing build tools: cmake ninja"                                                  | Run `./install.sh --install-deps`, or install CMake, Ninja and a C++ compiler yourself.                                                                                                                       |
| "CMake … is too old"                                                                | Install a newer CMake.                                                                                                                                                                                        |
| "Configuring failed." with **Missing packages** or **Packages older than required** | Run the printed install command, or `./install.sh --install-deps`. For old packages, compare with the [compatibility baseline](philosophy/compatibility.md); the distribution may be too old.                 |
| "Configuring failed." with **CMake reported**                                       | Read the quoted CMake error and `install-logs/configure.log`.                                                                                                                                                 |
| "The build failed." with **First errors**                                           | Fix the first compiler error, not the ones that follow it. Run again to resume. If it persists on the latest `main`, report it with the toolchain shown and the log.                                          |
| Warning: "the compiler ran out of memory; retrying with one job"                    | Information only. If the retry also fails, close other applications or add swap, or pass `--jobs 1`.                                                                                                          |
| "this build tree installed Plasma Impresario under …"                               | The tree installed to another prefix. Run `./install.sh --uninstall` first, or use another `--build-dir` to keep both installs.                                                                               |
| Warning: "the build tree was configured for … resetting its CMake cache"            | Information only: the tree came from another checkout or generator, and the installer starts its cache over.                                                                                                  |
| "refusing to delete …: it is not a CMake build tree"                                | `--clean` was given a directory that is not a build tree. Check `--build-dir`.                                                                                                                                |
| "nothing to uninstall …"                                                            | Use the build tree that installed Plasma Impresario with `--build-dir`; for the earlier installer, `--build-dir build`.                                                                                       |
| Warning: "Icon cache in … may be stale"                                             | Install `gtk-update-icon-cache` and run `gtk-update-icon-cache --force --ignore-theme-index "$PREFIX/share/icons/hicolor"`. Run `kbuildsycoca6`, or log out and back in, if the old icon remains.             |
| Warning: "could not convert …; remove its Trojita files manually"                   | Remove the files listed in [upgrading](#upgrading-from-trojitá-or-plasma-mail) from that prefix yourself, or keep it with `--keep-legacy`.                                                                    |
| Warning about the AppArmor profile                                                  | See [renderer sandbox on Ubuntu](#renderer-sandbox-on-ubuntu): install `apparmor_parser`, run again without `--no-apparmor`, or install to a prefix without AppArmor pattern characters. Keep the sandbox on. |
| Warning: "xdg-mime not found"                                                       | Choose Plasma Impresario in **System Settings › Default Applications › Email client**.                                                                                                                        |

</details>

| Problem                                                | What to do                                                                                                                                                                                                                                                        |
| ------------------------------------------------------ | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `plasma-impresario` is not found on the command line   | Add `~/.local/bin` (or `PREFIX/bin`) to `PATH`. The application-menu launcher does not depend on it.                                                                                                                                                              |
| The launcher is missing with a custom prefix           | Plasma must search the prefix's `share` directory through `XDG_DATA_HOME` or `XDG_DATA_DIRS`. Configure the session environment before logging in, or use the default prefix.                                                                                     |
| The application menu still shows the old launcher      | Run `kbuildsycoca6`, or log out and back in.                                                                                                                                                                                                                      |
| Messages do not display                                | The build is renderer-free. Rebuild with the default `--with-webengine`.                                                                                                                                                                                          |
| Messages do not display on Ubuntu 24.04 or later       | The renderer sandbox may lack its AppArmor profile. Check that `/etc/apparmor.d/plasma-impresario` names the installed binary, run the installer again without `--no-apparmor`, and see the [renderer sandbox](#renderer-sandbox-on-ubuntu). Keep the sandbox on. |
| A feature is missing                                   | Run `./install.sh --check` and install the packages its report names, then install again.                                                                                                                                                                         |
| The handbook or man page describes Trojitá             | Both come from the historical [`docs/old`](old/README.md) archive and may describe old behavior.                                                                                                                                                                  |
| The password is asked for at every start               | Check the password plugin in the general settings. QtKeychain, the default for new profiles, needs the QtKeychain feature at build time and KWallet or the Secret Service running in the session.                                                                 |
| An account fails to connect or behaves oddly           | Start with `plasma-impresario --log-to-disk` and reproduce the problem. The log is written to `trojita-connection-log` in the cache folder. It can contain mail and personal data; delete it afterwards and redact it before sharing.                             |
| A certificate warning appears                          | Reject it unless the provider confirms the certificate; see [safe operating guidance](CAVEATS.md#safe-operating-guidance).                                                                                                                                        |
| **Connect…** for Nextcloud is disabled                 | Nextcloud app passwords are kept only in encrypted password storage. Choose QtKeychain as the password plugin in the general settings, with KWallet or the Secret Service running.                                                                                |
| Nextcloud accounts from System Settings are not listed | The build has no KDE Online Accounts support; see [optional features](#optional-features), or connect the server in **Settings › Integrations › Nextcloud**.                                                                                                      |
| The theme or layout looks wrong after a change         | Start with `plasma-impresario --reset-appearance`, or `--no-workspace-appearance` to skip workspace overrides.                                                                                                                                                    |
| A clean configuration is needed to compare             | Start with `plasma-impresario --profile test`. The profile has its own accounts, settings file and cache; only `plasma-impresariorc` is shared.                                                                                                                   |

## Security

Report vulnerabilities privately as described in the
[security policy](../SECURITY.md). The
[security summary](CAVEATS.md#security-and-data-protection) lists how
connections, credentials, message content and cached data are protected today,
and what is not yet protected. The installer downloads nothing itself: with
`--install-deps`, packages come from the distribution's configured repositories.

## Development checks

For a development build with tests, use the
[manual build commands](../CONTRIBUTING.md#building-and-testing). The
installer's own checks use mock build tools and package managers, so nothing is
built, installed or downloaded. They need bash 4 and GNU coreutils, and run as
the `test_Installer` CTest case on Linux:

```bash
bash tests/test_install.sh
shellcheck install.sh tests/test_install.sh
```

After installing to a temporary prefix, check the installed binary, launchers,
metadata and icons:

```bash
python3 tests/test_installed_identity.py "$PREFIX" share
```

On hosts without Plasma, use the headless dev container described in
[building outside Plasma](../CONTRIBUTING.md#building-outside-plasma). The
[compatibility baseline](philosophy/compatibility.md) records tested
environments, and [end-to-end coverage](quality/e2e-coverage.md#how-to-run) the
live tests against disposable IMAP, POP3, JMAP and Nextcloud servers. Live
account and desktop workflows remain subject to
[pending verification](TODO.md#pending-verification).

[badge-build]: https://img.shields.io/badge/build-RelWithDebInfo-0969da
[badge-distros]:
  https://img.shields.io/badge/distributions-Arch_%7C_Fedora_%7C_Debian_%7C_openSUSE-1d99f3
[badge-installer]: https://img.shields.io/badge/installer-install.sh-8250df
[badge-prefix]: https://img.shields.io/badge/default_prefix-~%2F.local-1a7f37
[backlog]: https://img.shields.io/badge/Backlog-6e7781
[limitation]: https://img.shields.io/badge/Limitation-bc4c00
[needs-verification]: https://img.shields.io/badge/Needs_verification-0969da
[new]: https://img.shields.io/badge/New-8250df
[unsupported]: https://img.shields.io/badge/Unsupported-6e7781
[verified]: https://img.shields.io/badge/Verified-1a7f37
