#!/usr/bin/env bash
# Builds and installs Plasma Impresario, the IMAP mail client for KDE Plasma.
# Re-runnable: each run rebuilds only what changed, and --uninstall removes
# exactly what the install wrote.
#
#   ./install.sh                 build and install for the current user (~/.local)
#   ./install.sh --default       ... and make Plasma Impresario the default mail client
#   ./install.sh --install-deps  install the distribution packages first, then build
#   ./install.sh --system        build and install under /usr/local (uses sudo)
#   ./install.sh --check         check dependencies and optional features only
#   ./install.sh --deps          print the packages to install on this distribution
#   ./install.sh --uninstall     remove the install; settings, passwords and mail are kept
#
# Run ./install.sh --help for all options.
set -euo pipefail

SRC_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEFAULT_BUILD_DIR="$SRC_DIR/build-install"
BUILD_DIR="${PLASMA_IMPRESARIO_BUILD_DIR:-$DEFAULT_BUILD_DIR}"
APP_NAME="Plasma Impresario"
APP_ID="io.github.mikepadiernos.plasma_impresario"
DESKTOP_ID="$APP_ID.desktop"
LEGACY_DESKTOP_ID="org.kde.trojita"
BINARY="plasma-impresario"
MIME_TYPES=(x-scheme-handler/mailto x-scheme-handler/mid)
ISSUES_URL="https://github.com/mikepadiernos/plasma-impresario/issues"
# Rough peak memory of one compile job, used to cap the default job count.
JOB_MEMORY_KIB=$((1536 * 1024))

OS_RELEASE_FILE="${PLASMA_IMPRESARIO_OS_RELEASE:-${PLASMA_MAIL_OS_RELEASE:-/etc/os-release}}"
# Colon-separated prefixes that may hold a Trojita or Plasma Mail installation from before the rename.
LEGACY_PREFIXES="${LEGACY_PREFIXES-/usr/local:$HOME/.local}"
USERNS_RESTRICTION_FILE="${PLASMA_IMPRESARIO_USERNS_SYSCTL:-/proc/sys/kernel/apparmor_restrict_unprivileged_userns}"
APPARMOR_DIR="${PLASMA_IMPRESARIO_APPARMOR_DIR:-/etc/apparmor.d}"

mode=""
mode_option=""
scope=""
prefix=""
make_default=0
install_deps=0
build_type=RelWithDebInfo
jobs=""
clean=0
cmake_args=()
webengine="${WITH_WEBENGINE:-true}"
convert_legacy="${CONVERT_LEGACY:-true}"
install_apparmor="${INSTALL_APPARMOR:-true}"

# ---------------------------------------------------------------------------
# Output
# ---------------------------------------------------------------------------

if [ -t 1 ] && [ -z "${NO_COLOR:-}" ]; then
    BOLD=$'\033[1m' DIM=$'\033[2m' RED=$'\033[31m' GREEN=$'\033[32m'
    YELLOW=$'\033[33m' BLUE=$'\033[34m' RESET=$'\033[0m'
else
    BOLD="" DIM="" RED="" GREEN="" YELLOW="" BLUE="" RESET=""
fi

say() { printf '%s==>%s %s%s%s\n' "$BLUE$BOLD" "$RESET" "$BOLD" "$*" "$RESET"; }
note() { printf '    %s\n' "$*"; }
warn() { printf '%swarning:%s %s\n' "$YELLOW$BOLD" "$RESET" "$*" >&2; }
die() { printf '%serror:%s %s\n' "$RED$BOLD" "$RESET" "$*" >&2; exit 1; }
heading() { printf '\n%s%s%s\n' "$BOLD" "$*" "$RESET"; }

usage() {
    awk 'NR > 1 && /^#/ { sub(/^# ?/, ""); print; next } NR > 1 { exit }' "$0"
    cat <<EOF

Where to install:
  --user               under ~/.local (default; no root needed)
  --system             under /usr/local, using sudo
  --prefix DIR         under DIR, using sudo only when DIR is not writable

Desktop integration:
  --default            make Plasma Impresario the default mail client for
                       mailto: and mid: links (per user; undone by --uninstall)
  --keep-legacy        leave Trojita and Plasma Mail installations and the mail
                       handlers that point at them unchanged
  --no-apparmor        do not install the AppArmor profile that lets the
                       message renderer's sandbox start where unprivileged
                       user namespaces are restricted (Ubuntu 24.04 and later)

Build:
  --install-deps       install the build and optional packages with the
                       distribution's package manager first (uses sudo)
  --with-webengine     build the message reader with Qt WebEngine (default)
  --without-webengine  build without message viewing (an incomplete client)
  --debug              build with CMAKE_BUILD_TYPE=Debug (default: RelWithDebInfo)
  --jobs N, -j N       parallel compile jobs (default: CMAKE_BUILD_PARALLEL_LEVEL,
                       else one per CPU core, capped so each job has about
                       1.5 GiB of available memory)
  --clean              delete the build tree first and build from scratch
  --build-dir DIR      build tree to use instead of ./build-install
  -DNAME=VALUE         pass a setting to CMake, such as -DWITH_KACCOUNTS=OFF

Other:
  --check              configure only: report missing dependencies and which
                       optional features the build will include
  --build-only         configure and build, but do not install
  --deps               print the build and optional packages and exit
  --uninstall          remove what this build tree installed, the compatibility
                       links and AppArmor profile it added, and the autostart
                       entry Plasma Impresario wrote; settings, passwords,
                       the cache and local mail are kept
  -h, --help           show this help

Environment:
  PLASMA_IMPRESARIO_BUILD_DIR  build tree to use instead of ./build-install
  CMAKE_BUILD_PARALLEL_LEVEL   default number of compile jobs
  WITH_WEBENGINE               true (default), auto or false
  CONVERT_LEGACY=false         same as --keep-legacy
  INSTALL_APPARMOR=false       same as --no-apparmor
  LEGACY_PREFIXES              colon-separated prefixes searched for older
                               installations (default: /usr/local:~/.local)
  NO_COLOR                     turn off coloured output
EOF
}

# ---------------------------------------------------------------------------
# Arguments
# ---------------------------------------------------------------------------

# set_mode MODE OPTION: the operation modes exclude each other.
set_mode() {
    if [ -n "$mode" ] && [ "$mode" != "$1" ]; then
        die "$mode_option and $2 cannot be combined (see --help)"
    fi
    mode="$1"
    mode_option="$2"
}

while [ $# -gt 0 ]; do
    case "$1" in
        --user) scope=user ;;
        --system) scope=system ;;
        --prefix) shift; prefix="${1:-}"; [ -n "$prefix" ] || die "--prefix needs a directory"; scope=custom ;;
        --prefix=*) prefix="${1#*=}"; [ -n "$prefix" ] || die "--prefix needs a directory"; scope=custom ;;
        --default) make_default=1 ;;
        --keep-legacy) convert_legacy=false ;;
        --no-apparmor) install_apparmor=false ;;
        --install-deps) install_deps=1 ;;
        --with-webengine) webengine=true ;;
        --without-webengine) webengine=false ;;
        --debug) build_type=Debug ;;
        --jobs|-j) shift; jobs="${1:-}" ;;
        --jobs=*) jobs="${1#*=}" ;;
        --clean) clean=1 ;;
        --build-dir) shift; BUILD_DIR="${1:-}"; [ -n "$BUILD_DIR" ] || die "--build-dir needs a directory" ;;
        --build-dir=*) BUILD_DIR="${1#*=}"; [ -n "$BUILD_DIR" ] || die "--build-dir needs a directory" ;;
        -D?*) cmake_args+=("$1") ;;
        --check) set_mode check --check ;;
        --build-only) set_mode build --build-only ;;
        --deps) set_mode deps --deps ;;
        --uninstall) set_mode uninstall --uninstall ;;
        --check-deps)
            warn "--check-deps is now --check, which also verifies versions through CMake"
            set_mode check --check-deps ;;
        --no-deps)
            warn "--no-deps is no longer needed: packages are installed only with --install-deps" ;;
        -h|--help) usage; exit 0 ;;
        *) die "unknown option: $1 (see --help)" ;;
    esac
    shift
done
[ -n "$mode" ] || mode=install

if [ -n "$jobs" ]; then
    case "$jobs" in
        *[!0-9]*|0) die "--jobs needs a positive number" ;;
    esac
elif [ -n "${CMAKE_BUILD_PARALLEL_LEVEL:-}" ]; then
    case "$CMAKE_BUILD_PARALLEL_LEVEL" in
        *[!0-9]*|0) ;;
        *) jobs="$CMAKE_BUILD_PARALLEL_LEVEL" ;;
    esac
fi

case "$webengine" in
    true|auto) webengine=true ;;
    false) ;;
    *) die "invalid WITH_WEBENGINE value '$webengine': use true, auto or false" ;;
esac

case "$BUILD_DIR" in /*) ;; *) BUILD_DIR="$PWD/$BUILD_DIR" ;; esac
BUILD_DIR="${BUILD_DIR%/}"
LOG_DIR="$BUILD_DIR/install-logs"

# ---------------------------------------------------------------------------
# Build tree helpers
# ---------------------------------------------------------------------------

# The value of a CMake cache entry, or nothing when there is no cache.
cache_value() {
    [ -f "$BUILD_DIR/CMakeCache.txt" ] || return 0
    sed -n "s/^$1:[A-Z]*=//p" "$BUILD_DIR/CMakeCache.txt" | head -n 1
}

# Whether a cache entry holds a found package directory, path or true flag.
cache_found() {
    local value
    value="$(cache_value "$1")"
    [ -n "$value" ] && [ "${value%NOTFOUND}" = "$value" ] && [ "$value" != 0 ] && [ "$value" != OFF ]
}

# The version of a CMake package found while configuring.
package_version() {
    local dir
    dir="$(cache_value "$1_DIR")"
    [ -n "$dir" ] || return 0
    cat "$dir/$1"ConfigVersion*.cmake 2>/dev/null |
        sed -n 's/^ *set(PACKAGE_VERSION "\([^"]*\)").*/\1/p' | head -n 1
}

project_setting() {
    [ -f "$SRC_DIR/CMakeLists.txt" ] || return 0
    sed -n "s/^set($1 \"*\([^\")]*\)\"*)/\1/p" "$SRC_DIR/CMakeLists.txt" | head -n 1
}

project_version() {
    [ -f "$SRC_DIR/src/plasma-impresario-version" ] || return 0
    head -n 1 "$SRC_DIR/src/plasma-impresario-version"
}

QT_MIN_VERSION="$(project_setting QT_REQUIRED_VERSION)"
KF_MIN_VERSION="$(project_setting KF_MIN_VERSION)"
CMAKE_MIN_VERSION="$(sed -n 's/^cmake_minimum_required(VERSION \([0-9.]*\).*/\1/p' "$SRC_DIR/CMakeLists.txt" | head -n 1)"

# ---------------------------------------------------------------------------
# Install prefix and privileges
# ---------------------------------------------------------------------------

case "$scope" in
    user) prefix="$HOME/.local" ;;
    system) prefix=/usr/local ;;
    custom) case "$prefix" in /*) ;; *) prefix="$PWD/$prefix" ;; esac ;;
    "")
        # Uninstalling removes the install from wherever this tree put it.
        prefix="$HOME/.local"
        if [ "$mode" = uninstall ] && [ -n "$(cache_value CMAKE_INSTALL_PREFIX)" ]; then
            prefix="$(cache_value CMAKE_INSTALL_PREFIX)"
        fi ;;
esac
prefix="${prefix%/}"
[ -n "$prefix" ] || prefix=/

canonical_path() {
    if [ -d "$1" ]; then
        (cd -P -- "$1" && pwd)
    else
        printf '%s\n' "${1%/}"
    fi
}

writable_parent() {
    local dir="$1"
    while [ ! -e "$dir" ]; do dir="$(dirname "$dir")"; done
    [ -w "$dir" ]
}

need_sudo() {
    [ "$(id -u)" -ne 0 ] || return 1
    command -v sudo >/dev/null || die "root privileges are needed and sudo is not available"
}

# Runs a command as root only when the prefix is not writable.
as_owner() {
    if writable_parent "$prefix" || ! need_sudo; then
        "$@"
    else
        sudo "$@"
    fi
}

# Runs a command, using sudo when any listed path's directory is not writable.
# Usage: run_with_access PATH... -- COMMAND [ARGS...]
run_with_access() {
    local paths=() path
    while [ $# -gt 0 ] && [ "$1" != -- ]; do paths+=("$1"); shift; done
    shift
    for path in "${paths[@]}"; do
        if ! writable_parent "$(dirname "$path")" && need_sudo; then
            sudo "$@"
            return
        fi
    done
    "$@"
}

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------

REQUIRED_TOKENS=(toolchain cmake ninja ecm gettext pkgconfig qt-base qt-5compat qt-svg
    kf-itemmodels kf-colorscheme kf-config kf-coreaddons kf-i18n kf-kio
    kf-widgetsaddons kf-windowsystem)
# Feature lines: tokens|feature, in the order --deps prints them.
OPTIONAL_FEATURES=(
    "mimetic gpgmepp qgpgme|encrypted and signed mail (OpenPGP and S/MIME)"
    "qtkeychain|passwords in KWallet or the Secret Service"
    "kf-sonnet|spell checking"
    "kf-notifications|desktop notifications for new mail and account errors"
    "kf-filemetadata|attachment text in the offline search"
    "akonadi-contacts|the KDE address book"
    "akonadi-calendar|calendar events and tasks in My Day"
    "kaccounts|Nextcloud accounts from KDE Online Accounts"
    "qt-quick kf-service|the Plasma status and ticker widgets"
    "kf-doctools|the handbook"
    "ragel zlib|faster IMAP parsing and COMPRESS=DEFLATE"
)

read_os_release_value() {
    local key="$1" line value
    [ -r "$OS_RELEASE_FILE" ] || return 1
    while IFS= read -r line || [ -n "$line" ]; do
        case "$line" in "$key="*) ;; *) continue ;; esac
        value="${line#"$key"=}"
        case "$value" in
            \"*\") value="${value:1:${#value}-2}" ;;
            \'*\') value="${value:1:${#value}-2}" ;;
        esac
        printf '%s\n' "$value"
        return 0
    done <"$OS_RELEASE_FILE"
    return 1
}

distro_family() {
    local ids
    ids="$(read_os_release_value ID || true) $(read_os_release_value ID_LIKE || true)"
    case " $ids " in
        *" arch "*|*" manjaro "*|*" endeavouros "*|*" cachyos "*|*" garuda "*) echo arch ;;
        *" fedora "*|*" rhel "*|*" centos "*|*" rocky "*|*" almalinux "*|*" nobara "*) echo fedora ;;
        *" debian "*|*" ubuntu "*|*" neon "*|*" linuxmint "*|*" pop "*) echo debian ;;
        *" opensuse"*|*" suse "*|*" sles "*) echo suse ;;
        *) echo unknown ;;
    esac
}

distro_name() {
    read_os_release_value PRETTY_NAME || read_os_release_value ID || echo unknown
}

package_manager() {
    case "$1" in
        arch) echo pacman ;;
        fedora) echo dnf ;;
        debian) echo apt-get ;;
        suse) echo zypper ;;
    esac
}

install_command() {
    local sudo=""
    [ "$(id -u)" -eq 0 ] || sudo="sudo "
    case "$1" in
        arch) echo "${sudo}pacman -S --needed" ;;
        fedora) echo "${sudo}dnf install" ;;
        debian) echo "${sudo}apt-get install" ;;
        suse) echo "${sudo}zypper install" ;;
    esac
}

# The distribution package for a dependency token, or nothing when unknown.
package_for() {
    local family="$1" token="$2" module="${2#kf-}"
    case "$family:$token" in
        arch:toolchain) echo base-devel ;;
        arch:ecm) echo extra-cmake-modules ;;
        arch:pkgconfig) echo pkgconf ;;
        arch:qt-base) echo qt6-base ;;
        arch:qt-5compat) echo qt6-5compat ;;
        arch:qt-svg) echo qt6-svg ;;
        arch:qt-webengine) echo qt6-webengine ;;
        arch:qt-quick) echo qt6-declarative ;;
        arch:kf-kio|arch:kf-sonnet) echo "$module" ;;
        arch:kf-*) echo "k$module" ;;
        arch:qtkeychain) echo qtkeychain-qt6 ;;
        arch:akonadi-contacts) echo akonadi-contacts ;;
        arch:akonadi-calendar) echo akonadi-calendar ;;
        arch:kaccounts) echo kaccounts-integration ;;
        arch:mimetic|arch:gpgmepp|arch:qgpgme|arch:ragel|arch:zlib) echo "$token" ;;

        fedora:toolchain) echo gcc-c++ ;;
        fedora:ninja) echo ninja-build ;;
        fedora:ecm) echo extra-cmake-modules ;;
        fedora:pkgconfig) echo pkgconf-pkg-config ;;
        fedora:qt-base) echo qt6-qtbase-devel ;;
        fedora:qt-5compat) echo qt6-qt5compat-devel ;;
        fedora:qt-svg) echo qt6-qtsvg-devel ;;
        fedora:qt-webengine) echo qt6-qtwebengine-devel ;;
        fedora:qt-quick) echo qt6-qtdeclarative-devel ;;
        fedora:kf-kio|fedora:kf-sonnet) echo "kf6-$module-devel" ;;
        fedora:kf-*) echo "kf6-k$module-devel" ;;
        fedora:mimetic) echo mimetic-devel ;;
        fedora:gpgmepp) echo gpgmepp-devel ;;
        fedora:qgpgme) echo qgpgme-qt6-devel ;;
        fedora:qtkeychain) echo qtkeychain-qt6-devel ;;
        fedora:akonadi-contacts) echo akonadi-contacts-devel ;;
        fedora:akonadi-calendar) echo akonadi-calendar-devel ;;
        fedora:kaccounts) echo kaccounts-integration-qt6-devel ;;
        fedora:ragel) echo ragel ;;
        fedora:zlib) echo zlib-devel ;;

        debian:toolchain) echo build-essential ;;
        debian:ninja) echo ninja-build ;;
        debian:ecm) echo extra-cmake-modules ;;
        debian:pkgconfig) echo pkg-config ;;
        debian:qt-base) echo qt6-base-dev ;;
        debian:qt-5compat) echo qt6-5compat-dev ;;
        debian:qt-svg) echo qt6-svg-dev ;;
        debian:qt-webengine) echo qt6-webengine-dev ;;
        debian:qt-quick) echo qt6-declarative-dev ;;
        debian:kf-*) echo "libkf6$module-dev" ;;
        debian:mimetic) echo libmimetic-dev ;;
        debian:gpgmepp) echo libgpgmepp-dev ;;
        debian:qgpgme) echo libqgpgmeqt6-dev ;;
        debian:qtkeychain) echo qt6keychain-dev ;;
        debian:ragel) echo ragel ;;
        debian:zlib) echo zlib1g-dev ;;

        suse:toolchain) echo gcc-c++ ;;
        suse:ecm) echo kf6-extra-cmake-modules ;;
        suse:gettext) echo gettext-tools ;;
        suse:pkgconfig) echo pkgconf ;;
        suse:qt-base) echo qt6-base-devel ;;
        suse:qt-5compat) echo qt6-qt5compat-devel ;;
        suse:qt-svg) echo qt6-svg-devel ;;
        suse:qt-webengine) echo qt6-webenginewidgets-devel ;;
        suse:qt-quick) echo qt6-declarative-devel ;;
        suse:kf-kio|suse:kf-sonnet) echo "kf6-$module-devel" ;;
        suse:kf-*) echo "kf6-k$module-devel" ;;
        suse:ragel) echo ragel ;;
        suse:zlib) echo zlib-devel ;;

        arch:*|fedora:*|debian:*|suse:*)
            case "$token" in cmake|ninja|gettext) echo "$token" ;; esac ;;
    esac
}

# The dependency token for a CMake package name reported as missing.
token_for_cmake_package() {
    case "$1" in
        ECM) echo ecm ;;
        Gettext) echo gettext ;;
        PkgConfig) echo pkgconfig ;;
        Mimetic) echo mimetic ;;
        Gpgmepp) echo gpgmepp ;;
        QGpgmeQt6) echo qgpgme ;;
        Qt6Keychain) echo qtkeychain ;;
        KPim6AkonadiContact*) echo akonadi-contacts ;;
        KPim6AkonadiCalendar) echo akonadi-calendar ;;
        KAccounts6) echo kaccounts ;;
        ZLIB) echo zlib ;;
        RagelForImpresario) echo ragel ;;
        Qt6WebEngine*) echo qt-webengine ;;
        Qt6Core5Compat) echo qt-5compat ;;
        Qt6Svg*) echo qt-svg ;;
        Qt6Quick*|Qt6Qml*) echo qt-quick ;;
        Qt6*) echo qt-base ;;
        KF6) ;;
        KF6*) printf 'kf-%s\n' "$(printf '%s' "${1#KF6}" | tr '[:upper:]' '[:lower:]')" ;;
    esac
}

# Prints the de-duplicated packages for a list of tokens on one line.
packages_for() {
    local family="$1" token package packages=()
    shift
    for token in "$@"; do
        package="$(package_for "$family" "$token")"
        [ -z "$package" ] && continue
        case " ${packages[*]-} " in *" $package "*) ;; *) packages+=("$package") ;; esac
    done
    echo "${packages[*]-}"
}

required_tokens() {
    printf '%s\n' "${REQUIRED_TOKENS[@]}"
    [ "$webengine" = false ] || echo qt-webengine
}

optional_tokens() {
    local entry tokens=()
    for entry in "${OPTIONAL_FEATURES[@]}"; do
        read -r -a tokens <<<"${entry%%|*}"
        printf '%s\n' "${tokens[@]}"
    done
}

# Optional tools Plasma Impresario looks for when a feature is used.
RUNTIME_TOOLS=(
    "gpg|OpenPGP keys for encrypted and signed mail|gnupg|gnupg2|gnupg|gpg2"
    "clamd|virus scanning of attachments through ClamAV|clamav|clamd|clamav-daemon|clamav"
)

runtime_package() {
    local family="$1" entry="$2" arch fedora debian suse
    IFS='|' read -r _ _ arch fedora debian suse <<<"$entry"
    case "$family" in
        arch) echo "$arch" ;;
        fedora) echo "$fedora" ;;
        debian) echo "$debian" ;;
        suse) echo "$suse" ;;
    esac
}

tool_present() {
    command -v "$1" >/dev/null && return 0
    [ "$1" = clamd ] || return 1
    command -v clamdscan >/dev/null || [ -S /run/clamav/clamd.ctl ] || [ -S /run/clamd.scan/clamd.sock ]
}

print_deps() {
    local family command entry feature packages tokens=()
    family="$(distro_family)"
    command="$(install_command "$family")"

    heading "Required to build"
    note "A C++20 compiler, CMake $CMAKE_MIN_VERSION+, Ninja, gettext, Qt $QT_MIN_VERSION+ with"
    note "Qt WebEngine, and KDE Frameworks $KF_MIN_VERSION+."
    if [ "$family" = unknown ]; then
        note "Unrecognised distribution: install the development packages of"
        note "Extra CMake Modules, gettext, pkg-config, Qt 6 (Core, Core5Compat, DBus,"
        note "Network, Sql, Svg, Test, Widgets and WebEngineWidgets) and these KDE"
        note "Frameworks: ColorScheme Config CoreAddons I18n ItemModels KIO"
        note "WidgetsAddons WindowSystem."
    else
        mapfile -t tokens < <(required_tokens)
        printf '    %s%s %s%s\n' "$GREEN" "$command" "$(packages_for "$family" "${tokens[@]}")" "$RESET"
    fi

    heading "Optional features, detected when configuring"
    for entry in "${OPTIONAL_FEATURES[@]}"; do
        read -r -a tokens <<<"${entry%%|*}"
        feature="${entry#*|}"
        packages="$(packages_for "$family" "${tokens[@]}")"
        printf '    %-56s %s%s%s\n' "$feature:" "$GREEN" "${packages:+$command $packages}" "$RESET"
        [ -n "$packages" ] || note "  (install its development files)"
    done
    [ "$family" != arch ] || note "${DIM}mimetic is in the AUR on Arch-based systems.${RESET}"

    heading "Optional tools, looked up when a feature is used"
    for entry in "${RUNTIME_TOOLS[@]}"; do
        IFS='|' read -r _ feature _ <<<"$entry"
        packages="$(runtime_package "$family" "$entry")"
        printf '    %-56s %s%s%s\n' "$feature:" "$GREEN" "${packages:+$command $packages}" "$RESET"
    done
    note "KWallet or another Secret Service provider stores passwords when the"
    note "QtKeychain feature is built. Package versions must meet the minimums above."
}

package_installed() {
    case "$1" in
        arch) pacman -Qq "$2" >/dev/null 2>&1 ;;
        fedora|suse) rpm -q --whatprovides "$2" >/dev/null 2>&1 ;;
        debian) dpkg-query -W -f='${Status}' "$2" 2>/dev/null | grep -q "install ok installed" ;;
        *) return 1 ;;
    esac
}

package_available() {
    case "$1" in
        arch) pacman -Si "$2" >/dev/null 2>&1 ;;
        fedora) dnf -q info "$2" >/dev/null 2>&1 ;;
        debian) apt-cache show "$2" >/dev/null 2>&1 ;;
        suse) zypper -q info "$2" 2>/dev/null | grep -q . ;;
        *) return 1 ;;
    esac
}

# Installs the missing required packages and the optional ones the configured
# repositories provide, after an update of the package lists where needed.
install_packages() {
    local family manager package tokens=() missing=() skipped=() root=()
    family="$(distro_family)"
    [ "$family" != unknown ] ||
        die "unsupported distribution '$(distro_name)': install the packages listed by ./install.sh --deps yourself, then run the installer without --install-deps"
    manager="$(package_manager "$family")"
    command -v "$manager" >/dev/null ||
        die "no supported package manager found for '$(distro_name)' (expected $manager); install the packages listed by ./install.sh --deps yourself"

    say "Checking the $(distro_name) packages"
    mapfile -t tokens < <(required_tokens)
    for package in $(packages_for "$family" "${tokens[@]}"); do
        package_installed "$family" "$package" || missing+=("$package")
    done
    mapfile -t tokens < <(optional_tokens)
    for package in $(packages_for "$family" "${tokens[@]}"); do
        package_installed "$family" "$package" && continue
        if package_available "$family" "$package"; then
            missing+=("$package")
        else
            skipped+=("$package")
        fi
    done
    [ ${#skipped[@]} -eq 0 ] ||
        warn "optional packages not in the configured repositories: ${skipped[*]}; their features stay off (see ./install.sh --deps)"
    if [ ${#missing[@]} -eq 0 ]; then
        note "all build and optional packages are installed"
        return 0
    fi

    say "Installing ${missing[*]}"
    if need_sudo; then root=(sudo); fi
    case "$family" in
        arch) ${root[@]+"${root[@]}"} pacman -S --needed "${missing[@]}" ;;
        fedora) ${root[@]+"${root[@]}"} dnf install "${missing[@]}" ;;
        debian) ${root[@]+"${root[@]}"} apt-get update &&
            ${root[@]+"${root[@]}"} apt-get install --no-install-recommends "${missing[@]}" ;;
        suse) ${root[@]+"${root[@]}"} zypper install "${missing[@]}" ;;
    esac || die "installing packages with $manager failed; fix the error above and run the installer again"
}

check_tools() {
    local missing=() version
    command -v cmake >/dev/null || missing+=(cmake)
    command -v ninja >/dev/null || command -v ninja-build >/dev/null || missing+=(ninja)
    if [ -z "${CXX:-}" ] && ! command -v c++ >/dev/null && ! command -v g++ >/dev/null &&
        ! command -v clang++ >/dev/null; then
        missing+=("C++ compiler")
    fi
    if [ ${#missing[@]} -gt 0 ]; then
        printf '%serror:%s missing build tools: %s\n' "$RED$BOLD" "$RESET" "${missing[*]}" >&2
        note "Run ./install.sh --install-deps to install them, or see ./install.sh --deps." >&2
        exit 1
    fi
    version="$(cmake --version | sed -n 's/^cmake version \([0-9.]*\).*/\1/p')"
    if [ -n "$CMAKE_MIN_VERSION" ] && [ -n "$version" ] &&
        [ "$(printf '%s\n%s\n' "$CMAKE_MIN_VERSION" "$version" | sort -V | head -n 1)" != "$CMAKE_MIN_VERSION" ]; then
        die "CMake $version is too old; $APP_NAME needs CMake $CMAKE_MIN_VERSION or later"
    fi
}

# ---------------------------------------------------------------------------
# Configure, build and install
# ---------------------------------------------------------------------------

# Runs a command, appending its output to a log; on a terminal, Ninja's
# progress lines overwrite each other while other output scrolls normally.
run_logged() {
    local log="$1"
    shift
    "$@" 2>&1 | tee -a "$log" | show_progress
}

show_progress() {
    if [ ! -t 1 ]; then
        cat
        return
    fi
    local line width
    width="$(tput cols 2>/dev/null || echo 80)"
    while IFS= read -r line; do
        case "$line" in
            \[[0-9]*/[0-9]*\]\ *) printf '\r\033[K%s%s%s' "$DIM" "${line:0:$((width - 1))}" "$RESET" ;;
            *) printf '\r\033[K%s\n' "$line" ;;
        esac
    done
    printf '\r\033[K'
}

prepare_build_tree() {
    local old_prefix home generator saved=""
    old_prefix="$(cache_value CMAKE_INSTALL_PREFIX)"
    if [ -f "$BUILD_DIR/install_manifest.txt" ] &&
        [ -n "$old_prefix" ] && [ "$old_prefix" != "$prefix" ]; then
        die "this build tree installed $APP_NAME under $old_prefix. Run './install.sh --uninstall' to remove that install first, or use --build-dir to keep both."
    fi

    home="$(cache_value CMAKE_HOME_DIRECTORY)"
    generator="$(cache_value CMAKE_GENERATOR)"
    if [ "$clean" = 0 ] && [ -f "$BUILD_DIR/CMakeCache.txt" ] &&
        { { [ "$home" != "$SRC_DIR" ] && [ "$home" != "$(canonical_path "$SRC_DIR")" ]; } ||
            [ "$generator" != Ninja ]; }; then
        # Keeps the install manifest and logs, so --uninstall still works.
        warn "the build tree was configured for ${home:-another source} with ${generator:-another generator}; resetting its CMake cache"
        rm -rf -- "$BUILD_DIR/CMakeCache.txt" "$BUILD_DIR/CMakeFiles"
    fi

    if [ "$clean" = 1 ] && [ -e "$BUILD_DIR" ]; then
        [ -f "$BUILD_DIR/CMakeCache.txt" ] || [ -z "$(ls -A "$BUILD_DIR")" ] ||
            die "refusing to delete $BUILD_DIR: it is not a CMake build tree"
        say "Removing the build tree $BUILD_DIR"
        # Keep the record of installed files so --uninstall still works.
        if [ -f "$BUILD_DIR/install_manifest.txt" ]; then
            saved="$(mktemp)"
            cp "$BUILD_DIR/install_manifest.txt" "$saved"
        fi
        rm -rf -- "$BUILD_DIR"
        mkdir -p "$BUILD_DIR"
        [ -z "$saved" ] || mv "$saved" "$BUILD_DIR/install_manifest.txt"
    fi
    mkdir -p "$LOG_DIR"
}

missing_cmake_packages() {
    {
        sed -n 's/.*provided by "\([^"]*\)".*/\1/p' "$1"
        sed -n 's/.*Failed to find required Qt component "\([^"]*\)".*/Qt6\1/p' "$1"
        sed -n 's/.*Could NOT find \([A-Za-z0-9_]*\).*/\1/p' "$1"
        sed -n '/REQUIRED packages have not been found/,/^-- [A-Z]/s/^ \* \([A-Za-z0-9_]*\).*/\1/p' "$1"
    } | awk 'NF && $0 != "KF6" && $0 != "Qt6" && !seen[$0]++'
}

outdated_cmake_packages() {
    sed -n 's/.*for package "\([^"]*\)" that is compatible with requested version "\([^"]*\)".*/\1 (needs \2 or later)/p' "$1" |
        awk '!seen[$0]++'
}

configure_failed() {
    local log="$1" family missing outdated name token tokens=() packages
    family="$(distro_family)"
    missing="$(missing_cmake_packages "$log")"
    outdated="$(outdated_cmake_packages "$log")"
    printf '\n%sConfiguring failed.%s\n' "$RED$BOLD" "$RESET"
    if [ -n "$missing" ]; then
        heading "Missing packages"
        while IFS= read -r name; do
            note "$name"
            token="$(token_for_cmake_package "$name")"
            [ -z "$token" ] || tokens+=("$token")
        done <<<"$missing"
    fi
    if [ -n "$outdated" ]; then
        heading "Packages older than required"
        while IFS= read -r name; do note "$name"; done <<<"$outdated"
    fi
    if [ -z "$missing$outdated" ]; then
        heading "CMake reported"
        sed -n '/^CMake Error/,/^$/p' "$log" | head -n 25 | sed 's/^/    /'
    fi
    packages="$(packages_for "$family" "${tokens[@]-}")"
    if [ -n "$packages" ]; then
        heading "Install them with"
        printf '    %s%s %s%s\n' "$GREEN" "$(install_command "$family")" "$packages" "$RESET"
    fi
    case " ${tokens[*]-} " in
        *" qt-webengine "*)
            note "${DIM}--without-webengine builds without message viewing, an incomplete client.${RESET}" ;;
    esac
    echo
    note "Run ./install.sh --install-deps to install the packages, or ./install.sh --deps to list them."
    note "Full log: $log"
    exit 1
}

system_qt_after_homebrew_failure() {
    local log="$1" arg brew_prefix selected qt_config compat_config
    [ "$(distro_family)" = arch ] || return 1
    grep -Fq 'Failed to find required Qt component "Core5Compat"' "$log" || return 1
    [ -z "${Qt6_DIR:-}${Qt6_ROOT:-}${QT_ROOT:-}${CMAKE_PREFIX_PATH:-}${CMAKE_TOOLCHAIN_FILE:-}${CMAKE_FIND_ROOT_PATH:-}" ] || return 1
    for arg in "${cmake_args[@]}"; do
        case "$arg" in
            -DQt6*|-DQT_ROOT*|-DCMAKE_PREFIX_PATH*|-DCMAKE_TOOLCHAIN_FILE*|-DCMAKE_FIND_ROOT_PATH*) return 1 ;;
        esac
    done
    [ -z "$(cache_value CMAKE_PREFIX_PATH)" ] || return 1
    [ -z "$(cache_value CMAKE_TOOLCHAIN_FILE)" ] || return 1
    [ -z "$(cache_value CMAKE_FIND_ROOT_PATH)" ] || return 1
    [ -z "$(cache_value Qt6_ROOT)" ] || return 1
    command -v brew >/dev/null && command -v pacman >/dev/null || return 1
    brew_prefix="$(brew --prefix)" || return 1
    [ -n "$brew_prefix" ] || return 1
    selected="$(cache_value Qt6_DIR)"
    case "$selected" in
        "$brew_prefix"/*) ;;
        *) return 1 ;;
    esac
    qt_config="$(pacman -Ql qt6-base 2>/dev/null | sed -n 's|^qt6-base \(.*\/Qt6/Qt6Config\.cmake\)$|\1|p')" || return 1
    compat_config="$(pacman -Ql qt6-5compat 2>/dev/null | sed -n 's|^qt6-5compat \(.*\/Qt6Core5Compat/Qt6Core5CompatConfig\.cmake\)$|\1|p')" || return 1
    [ -f "$qt_config" ] && [ -f "$compat_config" ] || return 1
    [ "$(dirname "$(dirname "$qt_config")")" = "$(dirname "$(dirname "$compat_config")")" ] || return 1
    dirname "$qt_config"
}

configure() {
    local log="$LOG_DIR/configure.log" renderer=ON system_qt
    [ "$webengine" != false ] || renderer=OFF
    say "Configuring a $build_type build for $prefix"
    [ "$renderer" = ON ] || warn "building without Qt WebEngine: this build cannot display message contents"
    : >"$log"
    if ! cmake -S "$SRC_DIR" -B "$BUILD_DIR" -G Ninja \
        -DCMAKE_BUILD_TYPE="$build_type" \
        -DCMAKE_INSTALL_PREFIX="$prefix" \
        -DCMAKE_INSTALL_LIBDIR=lib \
        -DCMAKE_INSTALL_RPATH="$prefix/lib" \
        -DBUILD_TESTING=OFF \
        -DWITH_WEBENGINE="$renderer" \
        ${cmake_args[@]+"${cmake_args[@]}"} >>"$log" 2>&1; then
        system_qt="$(system_qt_after_homebrew_failure "$log")" || configure_failed "$log"
        warn "Homebrew Qt is missing Core5Compat; retrying with the distribution's Qt at $system_qt"
        mv "$log" "$LOG_DIR/configure-homebrew.log"
        if ! cmake -S "$SRC_DIR" -B "$BUILD_DIR" -G Ninja \
            '-UQt6*' -DQt6_DIR="$system_qt" \
            -DCMAKE_PREFIX_PATH="$(dirname "$(dirname "$(dirname "$system_qt")")")" \
            -DCMAKE_BUILD_TYPE="$build_type" \
            -DCMAKE_INSTALL_PREFIX="$prefix" \
            -DCMAKE_INSTALL_LIBDIR=lib \
            -DCMAKE_INSTALL_RPATH="$prefix/lib" \
            -DBUILD_TESTING=OFF \
            -DWITH_WEBENGINE="$renderer" \
            ${cmake_args[@]+"${cmake_args[@]}"} >"$log" 2>&1; then
            configure_failed "$log"
        fi
    fi
}

feature_line() {
    if [ "$1" = 1 ]; then
        printf '    %s✓%s %s\n' "$GREEN" "$RESET" "$2"
    else
        printf '    %s✗%s %s %s(%s)%s\n' "$YELLOW" "$RESET" "$2" "$DIM" "$3" "$RESET"
    fi
}

# feature OPTION "CACHE_ENTRY..." LABEL REASON: reports a feature that is on
# when its option is not OFF and every listed cache entry was found.
feature() {
    local option="$1" entries="$2" label="$3" reason="$4" entry on=1
    if [ -n "$option" ] && [ "$(cache_value "$option")" = OFF ]; then
        feature_line 0 "$label" "turned off with -D$option=OFF"
        return
    fi
    for entry in $entries; do cache_found "$entry" || on=0; done
    feature_line $on "$label" "$reason"
}

report_features() {
    local entry tool found=() missing=()
    heading "Toolchain"
    toolchain_report
    heading "Features in this build"
    if [ "$(cache_value WITH_WEBENGINE)" = OFF ]; then
        feature_line 0 "Message viewing" "built with --without-webengine"
    else
        feature "" Qt6WebEngineWidgets_DIR "Message viewing" "needs Qt WebEngine development files"
    fi
    feature WITH_CRYPTO_MESSAGES "Mimetic_LIBRARIES Gpgmepp_DIR QGpgmeQt6_DIR" \
        "Encrypted and signed mail" "needs mimetic, gpgmepp and QGpgme development files"
    feature WITH_QTKEYCHAIN_PLUGIN Qt6Keychain_DIR "Passwords in KWallet" "needs QtKeychain for Qt 6"
    feature WITH_SONNET_PLUGIN KF6Sonnet_DIR "Spell checking" "needs KF6 Sonnet development files"
    feature WITH_KNOTIFICATIONS KF6Notifications_DIR "Desktop notifications" "needs KF6 Notifications development files"
    feature WITH_KFILEMETADATA KF6FileMetaData_DIR "Attachment text in search" "needs KF6 FileMetaData development files"
    feature WITH_AKONADIADDRESSBOOK_PLUGIN "KPim6AkonadiContactCore_DIR KPim6AkonadiContactWidgets_DIR" \
        "KDE address book" "needs Akonadi Contacts development files"
    feature WITH_AKONADI_CALENDAR KPim6AkonadiCalendar_DIR "Calendar in My Day" "needs Akonadi Calendar development files"
    feature WITH_KACCOUNTS KAccounts6_DIR "Nextcloud from KDE Online Accounts" "needs KAccounts development files"
    feature WITH_PLASMA_WIDGETS "Qt6Quick_DIR KF6Service_DIR" "Plasma widgets" "needs Qt Quick and KF6 Service development files"
    feature "" KF6DocTools_DIR "Handbook" "needs KF6 DocTools development files"
    feature "" GETTEXT_MSGFMT_EXECUTABLE "Translations" "needs gettext's msgfmt"
    for entry in "${RUNTIME_TOOLS[@]}"; do
        IFS='|' read -r tool _ <<<"$entry"
        if tool_present "$tool"; then found+=("$tool"); else missing+=("$tool"); fi
    done
    heading "Optional tools"
    [ ${#found[@]} -eq 0 ] || note "${GREEN}found:${RESET}     ${found[*]}"
    [ ${#missing[@]} -eq 0 ] || note "${YELLOW}not found:${RESET} ${missing[*]} ${DIM}(see ./install.sh --deps)${RESET}"
}

toolchain_report() {
    local compiler
    compiler="$(cache_value CMAKE_CXX_COMPILER)"
    note "distribution : $(distro_name)"
    note "compiler     : $("${compiler:-c++}" --version 2>/dev/null | head -n 1 || true)"
    note "CMake        : $(cmake --version 2>/dev/null | head -n 1 | sed 's/^cmake version //')"
    note "Qt           : $(package_version Qt6Core)"
    note "Frameworks   : $(package_version KF6CoreAddons)"
}

default_jobs() {
    local cores available by_memory
    cores="$(nproc 2>/dev/null || getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)"
    available="$(awk '/^MemAvailable:/ { print $2 }' /proc/meminfo 2>/dev/null || true)"
    if [ -n "$available" ]; then
        by_memory=$((available / JOB_MEMORY_KIB))
        [ "$by_memory" -ge 1 ] || by_memory=1
        [ "$by_memory" -ge "$cores" ] || cores="$by_memory"
    fi
    echo "$cores"
}

ran_out_of_memory() {
    grep -qE 'Killed signal terminated program|internal compiler error: Killed|virtual memory exhausted|out of memory allocating|[Cc]annot allocate memory' "$1"
}

build() {
    local log="$LOG_DIR/build.log"
    : >"$log"
    say "Building with $1 parallel job$([ "$1" = 1 ] || echo s)"
    run_logged "$log" cmake --build "$BUILD_DIR" --parallel "$1"
}

build_failed() {
    local log="$LOG_DIR/build.log" errors
    printf '\n%sThe build failed.%s\n' "$RED$BOLD" "$RESET"
    errors="$(grep -E '(^|: )(fatal )?error:' "$log" | awk '!seen[$0]++' | head -n 8 || true)"
    if [ -n "$errors" ]; then
        heading "First errors"
        printf '%s\n' "$errors" | sed 's/^/    /'
    fi
    if ran_out_of_memory "$log"; then
        heading "Out of memory"
        note "The compiler ran out of memory even with one job. Close other"
        note "applications or add swap, then run the installer again."
    fi
    heading "Toolchain"
    toolchain_report
    echo
    note "Full log: $log"
    note "Run the installer again to resume. If the error persists on the latest"
    note "main, report it at $ISSUES_URL"
    note "with the toolchain above and the log."
    exit 1
}

install_files() {
    local log="$LOG_DIR/install.log" count
    say "Installing to $prefix"
    : >"$log"
    if ! as_owner cmake --install "$BUILD_DIR" >>"$log" 2>&1; then
        printf '\n%sInstalling failed.%s\n' "$RED$BOLD" "$RESET"
        tail -n 15 "$log" | sed 's/^/    /'
        note "Full log: $log"
        exit 1
    fi
    count="$(grep -c . "$BUILD_DIR/install_manifest.txt" 2>/dev/null || true)"
    note "${count:-0} files installed or up to date"
    # CMake creates the trojita alias with a script, so the manifest lacks it.
    [ ! -L "$prefix/bin/trojita" ] || note "$prefix/bin/trojita starts $BINARY"
}

# ---------------------------------------------------------------------------
# Desktop integration
# ---------------------------------------------------------------------------

DATA_HOME="${XDG_DATA_HOME:-$HOME/.local/share}"
CONFIG_HOME="${XDG_CONFIG_HOME:-$HOME/.config}"
AUTOSTART_FILE="$CONFIG_HOME/autostart/$DESKTOP_ID"
AUTOSTART_MARKER="X-Plasma-Impresario-Autostart=true"
APPARMOR_PROFILE="$APPARMOR_DIR/plasma-impresario"

refresh_desktop_db() {
    local applications="${1:-$prefix/share/applications}"
    if [ -d "$applications" ] && command -v update-desktop-database >/dev/null; then
        run_with_access "$applications/mimeinfo.cache" -- \
            update-desktop-database -q "$applications" 2>/dev/null || true
    fi
    if command -v kbuildsycoca6 >/dev/null; then
        kbuildsycoca6 --noincremental >/dev/null 2>&1 || true
    fi
}

set_default_handler() {
    local mime
    if ! command -v xdg-mime >/dev/null; then
        warn "xdg-mime not found; choose $APP_NAME in System Settings > Default Applications > Email client"
        return
    fi
    for mime in "${MIME_TYPES[@]}"; do xdg-mime default "$DESKTOP_ID" "$mime"; done
    note "mail client: $(xdg-mime query default x-scheme-handler/mailto 2>/dev/null || echo "$DESKTOP_ID")"
}

restore_default_handler() {
    local mime kmail=""
    command -v xdg-mime >/dev/null || return 0
    if [ -n "$(find /usr/share/applications /usr/local/share/applications \
        "$DATA_HOME/applications" -name org.kde.kmail2.desktop 2>/dev/null | head -n 1)" ]; then
        kmail=org.kde.kmail2.desktop
    fi
    for mime in "${MIME_TYPES[@]}"; do
        [ "$(xdg-mime query default "$mime" 2>/dev/null)" = "$DESKTOP_ID" ] || continue
        if [ -n "$kmail" ]; then
            xdg-mime default "$kmail" "$mime"
            note "$mime opens in KMail again"
        else
            note "choose a new $mime handler in System Settings > Default Applications"
        fi
    done
}

# On systems that restrict unprivileged user namespaces through AppArmor, the
# QtWebEngine renderer sandbox cannot start without a profile that allows
# them. Installs a minimal one for the binary instead of turning the sandbox off.
install_apparmor_profile() {
    local restricted="" binary tmp_profile template template_path
    [ -r "$USERNS_RESTRICTION_FILE" ] && restricted="$(<"$USERNS_RESTRICTION_FILE")"
    [ "$restricted" = 1 ] || return 0

    binary="$(canonical_path "$prefix/bin")/$BINARY"
    if [ "$install_apparmor" != true ]; then
        warn "unprivileged user namespaces are restricted and --no-apparmor was given; message viewing may fail until an AppArmor profile allows them for $binary"
        return 0
    fi
    # AppArmor pattern characters, quotes and control characters cannot be written safely.
    local unsafe='[][\\"*?{}^@,[:cntrl:]]'
    if [[ "$binary" =~ $unsafe ]]; then
        warn "cannot write an AppArmor profile for $binary; install into a path without AppArmor pattern characters, or see the renderer sandbox section of docs/INSTALL.md"
        return 0
    fi
    if ! command -v apparmor_parser >/dev/null; then
        warn "unprivileged user namespaces are restricted but apparmor_parser is missing; message viewing may fail. See the renderer sandbox section of docs/INSTALL.md"
        return 0
    fi
    template_path="$SRC_DIR/packaging/apparmor/plasma-impresario.in"
    if [ ! -r "$template_path" ] || ! template="$(<"$template_path")"; then
        warn "could not read the AppArmor template $template_path; message viewing may fail"
        return 0
    fi

    say "Allowing the message renderer's sandbox through AppArmor"
    tmp_profile="$(mktemp)"
    printf '%s\n' "${template//@BINARY@/"$binary"}" >"$tmp_profile"
    if run_with_access "$APPARMOR_PROFILE" -- install -m 0644 -- "$tmp_profile" "$APPARMOR_PROFILE" &&
        run_with_access "$APPARMOR_PROFILE" -- apparmor_parser -r -- "$APPARMOR_PROFILE"; then
        note "AppArmor profile installed: $APPARMOR_PROFILE"
    else
        warn "could not install or load the AppArmor profile $APPARMOR_PROFILE; message viewing may fail"
    fi
    rm -f -- "$tmp_profile"
    [ -e "$APPARMOR_DIR/QtWebEngineProcess" ] ||
        warn "$APPARMOR_DIR/QtWebEngineProcess is missing; the distribution's AppArmor profiles may be too old for the renderer's helper process"
}

remove_apparmor_profile() {
    if [ ! -f "$APPARMOR_PROFILE" ] || ! grep -Fq "/bin/$BINARY\"" "$APPARMOR_PROFILE"; then
        return 0
    fi
    if command -v apparmor_parser >/dev/null; then
        run_with_access "$APPARMOR_PROFILE" -- apparmor_parser -R -- "$APPARMOR_PROFILE" >/dev/null 2>&1 || true
    fi
    if run_with_access "$APPARMOR_PROFILE" -- rm -f -- "$APPARMOR_PROFILE"; then
        note "removed the AppArmor profile $APPARMOR_PROFILE"
    else
        warn "could not remove $APPARMOR_PROFILE"
    fi
}

# Files that only Trojita and Plasma Mail builds from before the rename install under a prefix.
legacy_install_files() {
    local legacy="$1" path candidates
    candidates=(
        "$legacy/bin/be.contacts"
        "$legacy/share/applications/$LEGACY_DESKTOP_ID.desktop"
        "$legacy/share/metainfo/$LEGACY_DESKTOP_ID.appdata.xml"
        "$legacy/share/icons/hicolor/32x32/apps/trojita.png"
        "$legacy/share/icons/hicolor/scalable/apps/trojita.svg"
        "$legacy/share/man/man1/trojita.1"
    )
    shopt -s nullglob
    candidates+=(
        "$legacy"/lib/libtrojita_plugins.so*
        "$legacy"/lib64/libtrojita_plugins.so*
        "$legacy"/lib/*-linux-gnu/libtrojita_plugins.so*
        "$legacy"/lib/trojita
        "$legacy"/lib64/trojita
        "$legacy"/lib/*-linux-gnu/trojita
        "$legacy"/share/locale/*/LC_MESSAGES/trojita_qt.qm
        "$legacy"/share/doc/HTML/*/trojita
    )
    shopt -u nullglob
    for path in "${candidates[@]}"; do
        if [ -e "$path" ] || [ -L "$path" ]; then printf '%s\n' "$path"; fi
    done
}

# Replaces a Trojita or Plasma Mail installation in another prefix: removes its
# files and keeps the trojita command working as a link to the new binary.
convert_legacy_prefix() {
    local legacy="$1" binary="$prefix/bin/$BINARY" file files=()
    while IFS= read -r file; do files+=("$file"); done < <(legacy_install_files "$legacy")
    say "Converting the Trojita installation in $legacy"
    # shellcheck disable=SC2016 # expanded by the inner shell
    if ! run_with_access ${files[@]+"${files[@]}"} "$legacy/bin/trojita" -- \
        sh -c 'rm -rf -- "$@" && ln -sfn -- "$0" "$1"' \
        "$binary" "$legacy/bin/trojita" ${files[@]+"${files[@]}"}; then
        warn "could not convert $legacy; remove its Trojita files manually"
        return 0
    fi
    for file in ${files[@]+"${files[@]}"}; do note "removed $file"; done
    note "$legacy/bin/trojita now starts $binary"
    refresh_desktop_db "$legacy/share/applications"
}

convert_legacy_installations() {
    local install_prefix legacy entry prefixes=() obsolete
    install_prefix="$(canonical_path "$prefix")"

    # The rename made this metadata obsolete; an in-place upgrade does not remove it.
    obsolete="$prefix/share/metainfo/$LEGACY_DESKTOP_ID.appdata.xml"
    if [ -e "$obsolete" ] && run_with_access "$obsolete" -- rm -f -- "$obsolete"; then
        note "removed the obsolete Trojita metadata $obsolete"
    fi

    [ -z "$LEGACY_PREFIXES" ] || IFS=':' read -r -a prefixes <<<"$LEGACY_PREFIXES"
    for entry in ${prefixes[@]+"${prefixes[@]}"}; do
        [ -n "$entry" ] || continue
        case "$entry" in
            /*) ;;
            *) warn "skipping legacy prefix '$entry': only absolute paths are supported"; continue ;;
        esac
        [ -d "$entry" ] || continue
        legacy="$(canonical_path "$entry")"
        case "$legacy" in
            /|/usr) note "skipping $legacy: the package manager owns it"; continue ;;
        esac
        # The new installation provides the trojita alias itself; an older Plasma Impresario is not legacy.
        [ "$legacy" != "$install_prefix" ] && [ ! -e "$legacy/bin/$BINARY" ] || continue
        if [ -f "$legacy/bin/trojita" ] && [ ! -L "$legacy/bin/trojita" ]; then
            convert_legacy_prefix "$entry"
        fi
    done
}

# Makes Plasma Impresario the mail handler wherever the user chose Trojita or Plasma Mail.
convert_mail_handler() {
    local list tmp_list changed=0
    for list in "$CONFIG_HOME/mimeapps.list" "$CONFIG_HOME/kde-mimeapps.list" \
        "$DATA_HOME/applications/mimeapps.list"; do
        # Only rewrite the caller's own files so a sudo-run installer cannot take ownership of them.
        if [ ! -f "$list" ] || [ ! -O "$list" ] || ! grep -Fq "$LEGACY_DESKTOP_ID.desktop" "$list"; then
            continue
        fi
        tmp_list="$(mktemp "$list.XXXXXX")"
        awk -v old="$LEGACY_DESKTOP_ID.desktop" -v new="$DESKTOP_ID" '
            /^[^#[][^=]*=/ && index($0, old) {
                key = substr($0, 1, index($0, "="))
                n = split(substr($0, length(key) + 1), ids, ";")
                line = key
                delete seen
                for (i = 1; i <= n; i++) {
                    id = (ids[i] == old) ? new : ids[i]
                    if (id == "" || seen[id]++)
                        continue
                    line = line id ";"
                }
                print line
                next
            }
            { print }
        ' "$list" >"$tmp_list"
        if cmp -s "$tmp_list" "$list"; then
            rm -f -- "$tmp_list"
            continue
        fi
        chmod --reference="$list" "$tmp_list" 2>/dev/null || true
        mv -f -- "$tmp_list" "$list"
        note "updated the mail handler associations in $list"
        changed=1
    done
    if [ "$changed" = 1 ] && command -v kbuildsycoca6 >/dev/null; then
        kbuildsycoca6 >/dev/null 2>&1 || true
    fi
}

# Removes per-user files Plasma Impresario wrote at runtime that would point
# at the removed install. Settings and session state are kept.
remove_user_integrations() {
    if [ -f "$AUTOSTART_FILE" ] && grep -Fxq "$AUTOSTART_MARKER" "$AUTOSTART_FILE"; then
        rm -f -- "$AUTOSTART_FILE"
        note "removed the autostart entry $AUTOSTART_FILE"
    fi
}

# Removes trojita links to the removed binary, in the prefix and in the
# legacy prefixes an earlier install converted.
remove_compat_links() {
    local binary="$prefix/bin/$BINARY" link entry prefixes=()
    [ -z "$LEGACY_PREFIXES" ] || IFS=':' read -r -a prefixes <<<"$LEGACY_PREFIXES"
    for entry in "$prefix" ${prefixes[@]+"${prefixes[@]}"}; do
        link="$entry/bin/trojita"
        [ -L "$link" ] || continue
        case "$(readlink "$link")" in
            "$BINARY"|"$binary") ;;
            *) continue ;;
        esac
        if run_with_access "$link" -- rm -f -- "$link"; then
            note "removed the compatibility link $link"
        fi
    done
}

# Removes the directories the manifest's files leave empty, but only the ones
# named after the application, such as the Plasma widget packages.
remove_empty_app_dirs() {
    local dir
    while IFS= read -r dir; do
        while case "$dir" in *plasma_impresario*|*plasmaimpresario*|*/trojita) true ;; *) false ;; esac &&
            [ -d "$dir" ] && [ -z "$(ls -A "$dir" 2>/dev/null)" ]; do
            as_owner rmdir -- "$dir" 2>/dev/null || break
            dir="$(dirname "$dir")"
        done
    done < <(sed 's|/[^/]*$||' "$1" | sort -ru)
}

running_note() {
    if command -v pgrep >/dev/null && pgrep -x "$BINARY" >/dev/null 2>&1; then
        note "${YELLOW}$APP_NAME is running; quit and start it again to use this version.${RESET}"
    fi
}

# ---------------------------------------------------------------------------
# Modes
# ---------------------------------------------------------------------------

uninstall() {
    local manifest="$BUILD_DIR/install_manifest.txt" count
    if [ ! -f "$manifest" ]; then
        if [ "$BUILD_DIR" = "$DEFAULT_BUILD_DIR" ] && [ -f "$SRC_DIR/build/install_manifest.txt" ]; then
            die "nothing to uninstall in $BUILD_DIR. Earlier versions of the installer used ./build: run './install.sh --uninstall --build-dir build'."
        fi
        die "nothing to uninstall: $manifest is missing. Use the build tree that installed $APP_NAME (--build-dir)."
    fi

    say "Removing the files installed under $prefix"
    count="$(grep -c . "$manifest" || true)"
    tr '\n' '\0' <"$manifest" | as_owner xargs -0 -r rm -f --
    remove_empty_app_dirs "$manifest"
    as_owner rm -f -- "$manifest"
    note "${count:-0} files removed"
    remove_compat_links

    say "Removing desktop integration"
    restore_default_handler
    remove_user_integrations
    remove_apparmor_profile
    refresh_desktop_db
    running_note

    printf '\n%s%s is uninstalled.%s Your settings, stored passwords, cache and\n' "$GREEN$BOLD" "$APP_NAME" "$RESET"
    echo "local mail are kept, and the build tree in $BUILD_DIR stays until you delete it."
    echo "docs/INSTALL.md lists where they are stored."
}

install_summary() {
    local version
    version="$(project_version)"
    if [ "$(cache_value WITH_WEBENGINE)" = OFF ]; then
        printf '\n%sIncomplete installation: message viewing is unavailable.%s\n' "$YELLOW$BOLD" "$RESET" >&2
        note "$APP_NAME ${version} is installed under $prefix without Qt WebEngine."
    else
        printf '\n%s%s %s is installed under %s%s\n' "$GREEN$BOLD" "$APP_NAME" "$version" "$prefix" "$RESET"
    fi
    note "plasma-impresario  the mail client"
    [ ! -e "$prefix/bin/trojita" ] || note "trojita            alias kept for older launchers and scripts"
    [ ! -e "$prefix/bin/be.contacts" ] || note "be.contacts        the built-in address book editor"
    if grep -q "plasmoids/$APP_ID" "$BUILD_DIR/install_manifest.txt" 2>/dev/null; then
        note "Plasma widgets     mail status and ticker, in Add Widgets"
    fi
    if command -v xdg-mime >/dev/null; then
        note "mail client: $(xdg-mime query default x-scheme-handler/mailto 2>/dev/null || echo none)"
    fi
    running_note
    case ":$PATH:" in
        *":$prefix/bin:"*) ;;
        *) note "$prefix/bin is not on PATH; the launcher entry works regardless." ;;
    esac
    [ "$make_default" = 1 ] || note "Run './install.sh --default' to open mailto: links in $APP_NAME."
}

install_plasma_impresario() {
    [ "$install_deps" = 0 ] || install_packages
    check_tools
    prepare_build_tree
    configure
    report_features
    [ "$mode" != check ] || exit 0

    echo
    [ -n "$jobs" ] || jobs="$(default_jobs)"
    if ! build "$jobs"; then
        if ran_out_of_memory "$LOG_DIR/build.log" && [ "$jobs" -gt 1 ]; then
            warn "the compiler ran out of memory; retrying with one job"
            build 1 || build_failed
        else
            build_failed
        fi
    fi
    if [ "$mode" = build ]; then
        printf '\n%sBuild complete; the application was not installed.%s\n' "$GREEN$BOLD" "$RESET"
        note "Build tree: $BUILD_DIR"
        exit 0
    fi

    install_files
    refresh_desktop_db
    [ "$webengine" = false ] || install_apparmor_profile
    if [ "$convert_legacy" = true ]; then
        convert_legacy_installations
        convert_mail_handler
    fi
    if [ "$make_default" = 1 ]; then
        say "Making $APP_NAME the default mail client"
        set_default_handler
    fi
    install_summary
}

case "$mode" in
    deps) print_deps ;;
    uninstall) uninstall ;;
    install|build|check) install_plasma_impresario ;;
esac
