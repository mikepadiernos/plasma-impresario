#!/usr/bin/env bash
# Checks install.sh with mock build tools and package managers; nothing is
# built, installed system-wide or downloaded.
# Mock scripts are written with single quotes on purpose.
# shellcheck disable=SC2016
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf -- "${tmp}"' EXIT
mkdir "${tmp}/bin" "${tmp}/limited" "${tmp}/home"

# ---------------------------------------------------------------------------
# Mock commands
# ---------------------------------------------------------------------------

cat > "${tmp}/bin/cmake" <<'EOF'
#!/usr/bin/env bash
printf '%s\n' "$*" >> "${INSTALL_TEST_CALLS}"
case "${1:-}" in
  --version) echo "cmake version 3.30.2"; exit 0 ;;
  --build)
    build="$2"; jobs="${4:-}"
    if [[ "${FAIL_BUILD:-}" == oom && "${jobs}" != 1 ]]; then
      echo "c++: fatal error: Killed signal terminated program cc1plus"; exit 1
    fi
    if [[ "${FAIL_BUILD:-}" == error ]]; then
      echo "src/Gui/Window.cpp:12:3: error: boom"; exit 1
    fi
    echo "[1/1] Linking CXX executable plasma-impresario"
    exit 0 ;;
  --install)
    build="$2"
    prefix="$(sed -n 's/^CMAKE_INSTALL_PREFIX:PATH=//p' "${build}/CMakeCache.txt")"
    widget="${prefix}/share/plasma/plasmoids/io.github.mikepadiernos.plasma_impresario.status"
    mkdir -p "${prefix}/bin" "${prefix}/share/applications" "${widget}"
    printf '#!/bin/sh\n' > "${prefix}/bin/plasma-impresario"
    chmod +x "${prefix}/bin/plasma-impresario"
    ln -sfn plasma-impresario "${prefix}/bin/trojita"
    touch "${prefix}/share/applications/io.github.mikepadiernos.plasma_impresario.desktop" "${widget}/metadata.json"
    printf '%s\n' "${prefix}/bin/plasma-impresario" \
      "${prefix}/share/applications/io.github.mikepadiernos.plasma_impresario.desktop" \
      "${widget}/metadata.json" > "${build}/install_manifest.txt"
    exit 0 ;;
esac
src="" build="" defines=()
retry=false
while [[ $# -gt 0 ]]; do
  case "$1" in
    -S) src="$2"; shift ;;
    -B) build="$2"; shift ;;
    '-UQt6*') retry=true ;;
    -D*) defines+=("${1#-D}") ;;
  esac
  shift
done
if [[ "${FAIL_HOMEBREW_QT:-}" == 1 && "${retry}" == false ]]; then
  mkdir -p "${build}"
  printf 'Qt6_DIR:PATH=%s/lib/cmake/Qt6\n' "${MOCK_SELECTED_QT:-${MOCK_BREW_PREFIX}}" > "${build}/CMakeCache.txt"
  [[ -z "${MOCK_CACHED_PREFIX:-}" ]] || printf 'CMAKE_PREFIX_PATH:UNINITIALIZED=%s\n' "${MOCK_CACHED_PREFIX}" >> "${build}/CMakeCache.txt"
  echo 'Failed to find required Qt component "Core5Compat".'
  exit 1
fi
if [[ "${FAIL_QT_RETRY:-}" == 1 && "${retry}" == true ]]; then
  echo 'CMake Error: system Qt retry failed'
  exit 1
fi
if [[ -n "${FAIL_CONFIGURE:-}" ]]; then
  cat <<'LOG'
CMake Error at CMakeLists.txt:140 (find_package):
  Could not find a package configuration file provided by "KF6Notifications"
  with any of the following names:
CMake Error at /usr/lib/cmake/Qt6/Qt6Config.cmake:180 (message):
  Failed to find required Qt component "WebEngineWidgets".
LOG
  exit 1
fi
mkdir -p "${build}"
{
  echo "CMAKE_HOME_DIRECTORY:INTERNAL=${src}"
  echo "CMAKE_GENERATOR:INTERNAL=Ninja"
  echo "CMAKE_CXX_COMPILER:FILEPATH=c++"
  echo "Qt6WebEngineWidgets_DIR:PATH=/usr/lib/cmake/Qt6WebEngineWidgets"
  echo "KF6Notifications_DIR:PATH=KF6Notifications_DIR-NOTFOUND"
  for define in "${defines[@]}"; do
    case "${define}" in
      CMAKE_INSTALL_PREFIX=*) echo "CMAKE_INSTALL_PREFIX:PATH=${define#*=}" ;;
      WITH_WEBENGINE=*) echo "WITH_WEBENGINE:BOOL=${define#*=}" ;;
    esac
  done
} > "${build}/CMakeCache.txt"
EOF
cat > "${tmp}/bin/pacman" <<'EOF'
#!/usr/bin/env bash
printf 'pacman %s\n' "$*" >> "${INSTALL_TEST_CALLS}"
case "${1:-}" in
  -Qq) [[ " ${MISSING:-} " != *" $2 "* ]] ;;
  -Ql) case "$2" in
    qt6-base) printf 'qt6-base %s\n' "${SYSTEM_QT_CONFIG:-/nonexistent}/Qt6/Qt6Config.cmake" ;;
    qt6-5compat) printf 'qt6-5compat %s\n' "${SYSTEM_QT_CONFIG:-/nonexistent}/Qt6Core5Compat/Qt6Core5CompatConfig.cmake" ;;
    *) exit 1 ;;
  esac ;;
  -Si) [[ " ${UNAVAILABLE:-} " != *" $2 "* ]] ;;
  -S) [[ "${PACKAGES_FAIL:-false}" != true ]] ;;
  *) exit 1 ;;
esac
EOF
cat > "${tmp}/bin/brew" <<'EOF'
#!/usr/bin/env bash
[[ "${1:-}" == --prefix ]] && printf '%s\n' "${MOCK_BREW_PREFIX:-/nonexistent}"
EOF
cat > "${tmp}/bin/rpm" <<'EOF'
#!/usr/bin/env bash
printf 'rpm %s\n' "$*" >> "${INSTALL_TEST_CALLS}"
[[ " ${MISSING:-} " != *" ${*: -1} "* ]]
EOF
cat > "${tmp}/bin/dnf" <<'EOF'
#!/usr/bin/env bash
printf 'dnf %s\n' "$*" >> "${INSTALL_TEST_CALLS}"
exit 0
EOF
cat > "${tmp}/bin/sudo" <<'EOF'
#!/usr/bin/env bash
printf 'sudo %s\n' "$*" >> "${INSTALL_TEST_CALLS}"
exec "$@"
EOF
cat > "${tmp}/bin/kbuildsycoca6" <<'EOF'
#!/usr/bin/env bash
printf 'kbuildsycoca6\n' >> "${INSTALL_TEST_CALLS}"
EOF
cat > "${tmp}/bin/xdg-mime" <<'EOF'
#!/usr/bin/env bash
printf 'xdg-mime %s\n' "$*" >> "${INSTALL_TEST_CALLS}"
store="${HOME}/xdg-mime-defaults"
touch "${store}"
case "$1 $2" in
  "default "*) grep -v "^$3=" "${store}" > "${store}.new" || true
               printf '%s=%s\n' "$3" "$2" >> "${store}.new"; mv "${store}.new" "${store}" ;;
  "query default") sed -n "s|^$3=||p" "${store}" ;;
esac
EOF
for tool in ninja c++; do printf '#!/usr/bin/env bash\necho "%s (mock) 1.0"\n' "${tool}" > "${tmp}/bin/${tool}"; done
chmod +x "${tmp}"/bin/*

export PATH="${tmp}/bin:${PATH}"
export INSTALL_TEST_CALLS="${tmp}/calls"
export CMAKE_BUILD_PARALLEL_LEVEL=2
export NO_COLOR=1
# Keep every step away from the real home folder, /usr/local and /etc.
export HOME="${tmp}/home"
export XDG_CONFIG_HOME="${tmp}/home/.config"
export XDG_DATA_HOME="${tmp}/home/.local/share"
export LEGACY_PREFIXES=""
export PLASMA_IMPRESARIO_BUILD_DIR="${tmp}/build"
export PLASMA_IMPRESARIO_OS_RELEASE="${tmp}/os-release"
export PLASMA_IMPRESARIO_USERNS_SYSCTL="${tmp}/userns-restricted"
export PLASMA_IMPRESARIO_APPARMOR_DIR="${tmp}/apparmor.d"
unset WITH_WEBENGINE CONVERT_LEGACY INSTALL_APPARMOR PLASMA_MAIL_OS_RELEASE
printf '0\n' > "${PLASMA_IMPRESARIO_USERNS_SYSCTL}"
mkdir "${PLASMA_IMPRESARIO_APPARMOR_DIR}"
printf 'ID=cachyos\nID_LIKE=arch\nPRETTY_NAME="CachyOS"\n' > "${PLASMA_IMPRESARIO_OS_RELEASE}"
install="${root}/install.sh"
out="${tmp}/output"
calls="${INSTALL_TEST_CALLS}"
status=0

# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------

run() {
  : > "${calls}"
  set +e
  "$@" > "${out}" 2>&1
  status=$?
  set -e
}
fail() {
  { echo "FAIL: $*"; echo "--- output"; cat "${out}"; echo "--- calls"; cat "${calls}"; } >&2
  exit 1
}
ok() { [[ "${status}" -eq 0 ]] || fail "${1:-command} exited with ${status}"; }
fails() { [[ "${status}" -ne 0 ]] || fail "${1:-command} unexpectedly succeeded"; }
has() { grep -Fq -- "$1" "${out}" || fail "output lacks: $1"; }
lacks() { ! grep -Fq -- "$1" "${out}" || fail "output unexpectedly has: $1"; }
called() { grep -Fq -- "$1" "${calls}" || fail "no call: $1"; }
not_called() { ! grep -Eq -- "$1" "${calls}" || fail "unexpected call matching: $1"; }
no_calls() { [[ ! -s "${calls}" ]] || fail "expected no commands to run"; }
fresh() { rm -rf -- "${tmp}/build" "${tmp}/install"; }

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------

run "${install}" --help
ok "--help"
for option in --user --system --prefix --default --install-deps --with-webengine --without-webengine \
  --keep-legacy --no-apparmor --debug --jobs --clean --build-dir --check --build-only --deps --uninstall; do
  has -- "${option}"
done
has "Builds and installs Plasma Impresario"

run "${install}" --check --uninstall
fails "conflicting modes"
has "--check and --uninstall cannot be combined"
no_calls

run "${install}" --bogus
fails "an unknown option"
has "unknown option: --bogus"

run "${install}" --jobs 0
fails "--jobs 0"
has "--jobs needs a positive number"

run env WITH_WEBENGINE=invalid "${install}"
fails "an invalid WITH_WEBENGINE"
has "invalid WITH_WEBENGINE value 'invalid'"
no_calls

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------

run "${install}" --deps
ok "--deps on Arch"
has "pacman -S --needed base-devel cmake ninja extra-cmake-modules gettext pkgconf qt6-base qt6-5compat qt6-svg"
has "kcolorscheme"
has "qt6-webengine"
has "qtkeychain-qt6"
has "mimetic is in the AUR"
not_called "^--build|^--install|^pacman -S "

run "${install}" --deps --without-webengine
lacks "qt6-webengine"

printf 'ID="example"\nID_LIKE="fedora rhel"\n' > "${PLASMA_IMPRESARIO_OS_RELEASE}"
run "${install}" --deps
has "dnf install gcc-c++ cmake ninja-build"
has "qt6-qtwebengine-devel"
has "kf6-kcolorscheme-devel"
lacks "pacman"

printf 'ID=unsupported\n' > "${PLASMA_IMPRESARIO_OS_RELEASE}"
run "${install}" --deps
ok "--deps on an unknown distribution"
has "Unrecognised distribution"

printf 'ID=arch\n' > "${PLASMA_IMPRESARIO_OS_RELEASE}"
fresh
run env MISSING="qt6-svg kcolorscheme mimetic" UNAVAILABLE="mimetic" "${install}" --install-deps --build-only
ok "--install-deps on Arch"
called "pacman -S --needed qt6-svg kcolorscheme"
not_called "^pacman -S .*mimetic"
has "optional packages not in the configured repositories: mimetic"
called "--build ${tmp}/build --parallel 2"
not_called "^--install"

fresh
run env MISSING="qt6-svg" PACKAGES_FAIL=true "${install}" --install-deps
fails "a failed package installation"
has "installing packages with pacman failed"
not_called "^-S |^--build|^--install"

run "${install}" --install-deps --check
ok "--install-deps with everything installed"
has "all build and optional packages are installed"
not_called "^pacman -S "

printf 'ID=fedora\n' > "${PLASMA_IMPRESARIO_OS_RELEASE}"
fresh
run env MISSING="kf6-kcolorscheme-devel" "${install}" --install-deps --check
ok "--install-deps on Fedora"
called "rpm -q --whatprovides kf6-kcolorscheme-devel"
called "dnf install kf6-kcolorscheme-devel"
not_called "^pacman"

printf 'ID=unsupported\n' > "${PLASMA_IMPRESARIO_OS_RELEASE}"
run "${install}" --install-deps
fails "--install-deps on an unknown distribution"
has "unsupported distribution"
no_calls

printf 'ID=arch\n' > "${PLASMA_IMPRESARIO_OS_RELEASE}"
for tool in bash dirname id sed head awk tr; do ln -sf "$(command -v "${tool}")" "${tmp}/limited/${tool}"; done
run env PATH="${tmp}/limited" "${install}" --install-deps
fails "--install-deps without a package manager"
has "no supported package manager found"
no_calls

run env PATH="${tmp}/limited" "${install}"
fails "missing build tools"
has "missing build tools: cmake ninja"
no_calls

# ---------------------------------------------------------------------------
# Configure, build and install
# ---------------------------------------------------------------------------

fresh
run "${install}" --check --prefix "${tmp}/install"
ok "--check"
called "-DCMAKE_INSTALL_PREFIX=${tmp}/install"
called "-DBUILD_TESTING=OFF"
called "-DCMAKE_INSTALL_LIBDIR=lib"
called "-DCMAKE_INSTALL_RPATH=${tmp}/install/lib"
called "-DCMAKE_BUILD_TYPE=RelWithDebInfo"
called "-DWITH_WEBENGINE=ON"
not_called "^--build|^--install"
has "Features in this build"
has "✓ Message viewing"
has "✗ Desktop notifications"

run "${install}" --check-deps --prefix "${tmp}/install"
ok "the --check-deps alias"
has "--check-deps is now --check"
not_called "^--build|^--install"

fresh
run "${install}" --build-only --debug -DWITH_KACCOUNTS=OFF
ok "--build-only"
called "-DCMAKE_BUILD_TYPE=Debug"
called "-DWITH_KACCOUNTS=OFF"
called "--build ${tmp}/build --parallel 2"
not_called "^--install"
has "Build complete; the application was not installed."

run "${install}" --build-only -j 3
called "--build ${tmp}/build --parallel 3"

fresh
run "${install}" --no-deps --prefix "${tmp}/install path"
ok "an install into a prefix with a space"
has "--no-deps is no longer needed"
called "-DCMAKE_INSTALL_PREFIX=${tmp}/install path"
called "--install ${tmp}/build"
has "Plasma Impresario 0.7-git is installed under ${tmp}/install path"
has "Plasma widgets"
has "Run './install.sh --default'"
[[ -f "${tmp}/build/install_manifest.txt" && -L "${tmp}/install path/bin/trojita" ]] || fail "install left no manifest or alias"

run "${install}" --prefix "${tmp}/other"
fails "a second prefix for the same build tree"
has "this build tree installed Plasma Impresario under ${tmp}/install path"
not_called "^--build|^--install"
rm -rf -- "${tmp}/install path"

fresh
run "${install}" --without-webengine --prefix "${tmp}/install"
ok "--without-webengine"
called "-DWITH_WEBENGINE=OFF"
has "this build cannot display message contents"
has "Incomplete installation: message viewing is unavailable."
has "✗ Message viewing (built with --without-webengine)"

run env WITH_WEBENGINE=false "${install}" --deps
lacks "qt6-webengine"

mkdir -p "${tmp}/stale/CMakeFiles"
printf 'CMAKE_HOME_DIRECTORY:INTERNAL=/elsewhere/project\nCMAKE_GENERATOR:INTERNAL=Unix Makefiles\n' > "${tmp}/stale/CMakeCache.txt"
touch "${tmp}/stale/CMakeFiles/stale" "${tmp}/stale/install_manifest.txt"
run "${install}" --check --build-dir "${tmp}/stale"
ok "a stale build tree"
has "resetting its CMake cache"
[[ ! -e "${tmp}/stale/CMakeFiles/stale" && -e "${tmp}/stale/install_manifest.txt" ]] || fail "stale cache not reset, or manifest lost"

mkdir -p "${tmp}/not-cmake"
touch "${tmp}/not-cmake/notes.txt"
run "${install}" --clean --check --build-dir "${tmp}/not-cmake"
fails "--clean on a directory that is not a build tree"
has "refusing to delete ${tmp}/not-cmake"
[[ -e "${tmp}/not-cmake/notes.txt" ]] || fail "--clean deleted a directory it does not own"

fresh
run env FAIL_CONFIGURE=1 "${install}"
fails "a failed configuration"
has "Configuring failed."
has "KF6Notifications"
has "pacman -S --needed knotifications qt6-webengine"
has "--without-webengine builds without message viewing"
not_called "^--build|^--install"

fresh
system_qt_cmake="${tmp}/system-qt/lib/cmake"
mkdir -p "${system_qt_cmake}/Qt6" "${system_qt_cmake}/Qt6Core5Compat"
touch "${system_qt_cmake}/Qt6/Qt6Config.cmake" "${system_qt_cmake}/Qt6Core5Compat/Qt6Core5CompatConfig.cmake"
run env FAIL_HOMEBREW_QT=1 MOCK_BREW_PREFIX="${tmp}/brew" SYSTEM_QT_CONFIG="${system_qt_cmake}" \
  "${install}" --check
ok "retry incomplete Homebrew Qt with system Qt"
called "-UQt6*"
called "-DQt6_DIR=${system_qt_cmake}/Qt6"
called "-DCMAKE_PREFIX_PATH=${tmp}/system-qt"
has "retrying with the distribution's Qt"

fresh
run env FAIL_HOMEBREW_QT=1 MOCK_BREW_PREFIX="${tmp}/brew" SYSTEM_QT_CONFIG="${system_qt_cmake}" \
  "${install}" --check -DQt6_DIR=/custom/qt
fails "explicit Qt choice is not overridden"
not_called "^-S .* -UQt6\\*"

fresh
run env FAIL_HOMEBREW_QT=1 MOCK_BREW_PREFIX="${tmp}/brew" SYSTEM_QT_CONFIG="${system_qt_cmake}" \
  CMAKE_PREFIX_PATH=/custom/qt "${install}" --check
fails "explicit CMake prefix is not overridden"
not_called "^-S .* -UQt6\\*"

fresh
run env FAIL_HOMEBREW_QT=1 MOCK_BREW_PREFIX="${tmp}/brew" SYSTEM_QT_CONFIG="${tmp}/missing" \
  "${install}" --check
fails "missing system Qt is not used as a fallback"
has "pacman -S --needed qt6-5compat"
not_called "^-S .* -UQt6\\*"

fresh
run env FAIL_HOMEBREW_QT=1 MOCK_BREW_PREFIX="${tmp}/brew" MOCK_SELECTED_QT="${tmp}/other" \
  SYSTEM_QT_CONFIG="${system_qt_cmake}" "${install}" --check
fails "non-Homebrew Qt is not overridden"
not_called "^-S .* -UQt6\\*"

fresh
run env FAIL_HOMEBREW_QT=1 MOCK_BREW_PREFIX="${tmp}/brew" MOCK_CACHED_PREFIX=/custom/qt \
  SYSTEM_QT_CONFIG="${system_qt_cmake}" "${install}" --check
fails "cached CMake prefix is not overridden"
not_called "^-S .* -UQt6\\*"

fresh
run env FAIL_HOMEBREW_QT=1 FAIL_QT_RETRY=1 MOCK_BREW_PREFIX="${tmp}/brew" \
  SYSTEM_QT_CONFIG="${system_qt_cmake}" "${install}" --check
fails "failed system Qt retry"
has "system Qt retry failed"
grep -Fq 'Failed to find required Qt component "Core5Compat"' "${tmp}/build/install-logs/configure-homebrew.log" \
  || fail "original Homebrew configure log was not preserved"

fresh
run env FAIL_BUILD=error "${install}" --prefix "${tmp}/install"
fails "a failed build"
has "The build failed."
has "error: boom"
has "${tmp}/build/install-logs/build.log"
not_called "^--install"

fresh
run env FAIL_BUILD=oom "${install}" --prefix "${tmp}/install"
ok "a build that runs out of memory"
has "retrying with one job"
called "--build ${tmp}/build --parallel 1"
called "--install ${tmp}/build"

# ---------------------------------------------------------------------------
# Default mail client and uninstall
# ---------------------------------------------------------------------------

fresh
run "${install}" --default --prefix "${tmp}/install"
ok "--default"
called "xdg-mime default io.github.mikepadiernos.plasma_impresario.desktop x-scheme-handler/mailto"
called "xdg-mime default io.github.mikepadiernos.plasma_impresario.desktop x-scheme-handler/mid"
has "mail client: io.github.mikepadiernos.plasma_impresario.desktop"

autostart="${XDG_CONFIG_HOME}/autostart/io.github.mikepadiernos.plasma_impresario.desktop"
mkdir -p "${XDG_CONFIG_HOME}/autostart"
printf '[Desktop Entry]\nX-Plasma-Impresario-Autostart=true\n' > "${autostart}"
printf 'profile plasma-impresario "%s/install/bin/plasma-impresario" flags=(unconfined) {\n}\n' "${tmp}" \
  > "${PLASMA_IMPRESARIO_APPARMOR_DIR}/plasma-impresario"
printf '#!/usr/bin/env bash\nprintf "apparmor_parser %%s\\n" "$*" >> "${INSTALL_TEST_CALLS}"\n' > "${tmp}/bin/apparmor_parser"
chmod +x "${tmp}/bin/apparmor_parser"
run "${install}" --uninstall
ok "--uninstall"
has "Removing the files installed under ${tmp}/install"
has "Plasma Impresario is uninstalled."
for path in bin/plasma-impresario bin/trojita share/applications/io.github.mikepadiernos.plasma_impresario.desktop \
  share/plasma/plasmoids/io.github.mikepadiernos.plasma_impresario.status; do
  [[ ! -e "${tmp}/install/${path}" && ! -L "${tmp}/install/${path}" ]] || fail "--uninstall left ${path}"
done
[[ -d "${tmp}/install/share/plasma/plasmoids" ]] || fail "--uninstall removed a shared directory"
[[ ! -e "${tmp}/build/install_manifest.txt" ]] || fail "--uninstall kept the manifest"
[[ ! -e "${autostart}" ]] || fail "--uninstall kept the autostart entry"
[[ ! -e "${PLASMA_IMPRESARIO_APPARMOR_DIR}/plasma-impresario" ]] || fail "--uninstall kept the AppArmor profile"
called "apparmor_parser -R -- ${PLASMA_IMPRESARIO_APPARMOR_DIR}/plasma-impresario"
if [[ -f /usr/share/applications/org.kde.kmail2.desktop ||
      -f /usr/local/share/applications/org.kde.kmail2.desktop ]]; then
  has "x-scheme-handler/mailto opens in KMail again"
else
  has "choose a new x-scheme-handler/mailto handler"
fi

printf '[Desktop Entry]\nExec=plasma-impresario\n' > "${autostart}"
run "${install}" --uninstall
fails "--uninstall without a manifest"
has "nothing to uninstall"
[[ -e "${autostart}" ]] || fail "an autostart entry the user made was removed"
rm -f -- "${autostart}" "${tmp}/bin/apparmor_parser"

# ---------------------------------------------------------------------------
# Trojita and Plasma Mail conversion
# ---------------------------------------------------------------------------

make_legacy_prefix() {
  local prefix="$1"
  mkdir -p "${prefix}/bin" "${prefix}/lib/trojita" "${prefix}/share/applications" \
    "${prefix}/share/metainfo" "${prefix}/share/icons/hicolor/32x32/apps" \
    "${prefix}/share/icons/hicolor/scalable/apps" "${prefix}/share/man/man1" \
    "${prefix}/share/locale/de/LC_MESSAGES" "${prefix}/share/doc/HTML/en/trojita"
  printf '#!/bin/sh\n' > "${prefix}/bin/trojita"
  chmod +x "${prefix}/bin/trojita"
  touch "${prefix}/bin/be.contacts" "${prefix}/lib/libtrojita_plugins.so.1" \
    "${prefix}/lib/trojita/trojita_plugin_QtKeychainPasswordPlugin.so" \
    "${prefix}/share/applications/org.kde.trojita.desktop" \
    "${prefix}/share/applications/unrelated.desktop" \
    "${prefix}/share/metainfo/org.kde.trojita.appdata.xml" \
    "${prefix}/share/icons/hicolor/32x32/apps/trojita.png" \
    "${prefix}/share/icons/hicolor/scalable/apps/trojita.svg" \
    "${prefix}/share/man/man1/trojita.1" \
    "${prefix}/share/locale/de/LC_MESSAGES/trojita_qt.qm" \
    "${prefix}/share/doc/HTML/en/trojita/index.html"
}

write_legacy_mimeapps() {
  mkdir -p "${XDG_CONFIG_HOME}"
  cat > "${XDG_CONFIG_HOME}/mimeapps.list" <<'EOF'
# Chosen in Trojita: org.kde.trojita.desktop
[Default Applications]
x-scheme-handler/mailto=org.kde.trojita.desktop;io.github.mikepadiernos.plasma_impresario.desktop;
text/html=firefox.desktop;

[Added Associations]
message/rfc822=org.kde.trojita.desktop;kmail.desktop;
EOF
}

expect_legacy_unchanged() {
  if [[ -L "$1/bin/trojita" || ! -e "$1/share/applications/org.kde.trojita.desktop" ]] \
    || ! grep -Fq "=org.kde.trojita.desktop;" "${XDG_CONFIG_HOME}/mimeapps.list"; then
    fail "$2 converted the legacy installation"
  fi
}

legacy="${tmp}/legacy"
current="${tmp}/current"
fresh
make_legacy_prefix "${legacy}"
make_legacy_prefix "${current}"
touch "${current}/bin/plasma-impresario"
ln -s /usr "${tmp}/usr-link"
mkdir -p "${tmp}/install/share/metainfo"
touch "${tmp}/install/share/metainfo/org.kde.trojita.appdata.xml"
write_legacy_mimeapps

run env LEGACY_PREFIXES="${legacy}:${current}:${tmp}/usr-link:${tmp}/missing:${tmp}/install:relative-legacy" \
  "${install}" --without-webengine --prefix "${tmp}/install"
ok "legacy conversion"
[[ "$(readlink "${legacy}/bin/trojita")" == "${tmp}/install/bin/plasma-impresario" ]] || fail "trojita does not start the new binary"
for path in bin/be.contacts lib/libtrojita_plugins.so.1 lib/trojita \
  share/applications/org.kde.trojita.desktop share/metainfo/org.kde.trojita.appdata.xml \
  share/icons/hicolor/32x32/apps/trojita.png share/icons/hicolor/scalable/apps/trojita.svg \
  share/man/man1/trojita.1 share/locale/de/LC_MESSAGES/trojita_qt.qm share/doc/HTML/en/trojita; do
  [[ ! -e "${legacy}/${path}" ]] || fail "legacy file ${path} was not removed"
done
[[ -e "${legacy}/share/applications/unrelated.desktop" ]] || fail "an unrelated launcher was removed"
has "Converting the Trojita installation in ${legacy}"
if [[ -L "${current}/bin/trojita" || ! -e "${current}/share/applications/org.kde.trojita.desktop" ]]; then
  fail "a prefix with Plasma Impresario installed was treated as legacy"
fi
has "skipping /usr: the package manager owns it"
has "skipping legacy prefix 'relative-legacy': only absolute paths are supported"
[[ ! -e "${tmp}/install/share/metainfo/org.kde.trojita.appdata.xml" ]] || fail "obsolete metadata kept"

cat > "${tmp}/expected-mimeapps" <<'EOF'
# Chosen in Trojita: org.kde.trojita.desktop
[Default Applications]
x-scheme-handler/mailto=io.github.mikepadiernos.plasma_impresario.desktop;
text/html=firefox.desktop;

[Added Associations]
message/rfc822=io.github.mikepadiernos.plasma_impresario.desktop;kmail.desktop;
EOF
cmp -s "${tmp}/expected-mimeapps" "${XDG_CONFIG_HOME}/mimeapps.list" || fail "unexpected mail handler associations"
grep -Fxq "kbuildsycoca6" "${calls}" || fail "kbuildsycoca6 did not run"

run env LEGACY_PREFIXES="${legacy}" "${install}" --without-webengine --prefix "${tmp}/install"
lacks "Converting"

run env LEGACY_PREFIXES="${legacy}" "${install}" --uninstall
ok "--uninstall after a conversion"
[[ ! -L "${legacy}/bin/trojita" ]] || fail "--uninstall kept a converted trojita link"

rm -rf -- "${legacy}"
make_legacy_prefix "${legacy}"
write_legacy_mimeapps
fresh
run env LEGACY_PREFIXES="${legacy}" "${install}" --without-webengine --keep-legacy --prefix "${tmp}/install"
expect_legacy_unchanged "${legacy}" "--keep-legacy"
run env CONVERT_LEGACY=false LEGACY_PREFIXES="${legacy}" "${install}" --without-webengine --prefix "${tmp}/install"
expect_legacy_unchanged "${legacy}" "CONVERT_LEGACY=false"
run env LEGACY_PREFIXES="${legacy}" "${install}" --without-webengine --build-only --prefix "${tmp}/install"
expect_legacy_unchanged "${legacy}" "--build-only"

# ---------------------------------------------------------------------------
# AppArmor profile for the renderer sandbox
# ---------------------------------------------------------------------------

printf '#!/usr/bin/env bash\nprintf "apparmor_parser %%s\\n" "$*" >> "${INSTALL_TEST_CALLS}"\n' > "${tmp}/bin/apparmor_parser"
chmod +x "${tmp}/bin/apparmor_parser"
profile="${PLASMA_IMPRESARIO_APPARMOR_DIR}/plasma-impresario"

fresh
run "${install}" --prefix "${tmp}/install"
[[ ! -e "${profile}" ]] || fail "a profile was installed without the user namespace restriction"
not_called "^apparmor_parser"

printf '1\n' > "${PLASMA_IMPRESARIO_USERNS_SYSCTL}"
run "${install}" --prefix "${tmp}/install"
ok "the AppArmor profile"
has "AppArmor profile installed: ${profile}"
grep -Fxq "profile plasma-impresario \"$(cd -P "${tmp}/install/bin" && pwd)/plasma-impresario\" flags=(unconfined) {" "${profile}" \
  || fail "the profile does not name the installed binary"
grep -Fxq "  userns," "${profile}" || fail "the profile does not allow user namespaces"
! grep -Fq "@BINARY@" "${profile}" || fail "the profile still contains its placeholder"
called "apparmor_parser -r -- ${profile}"
has "QtWebEngineProcess is missing"

: > "${PLASMA_IMPRESARIO_APPARMOR_DIR}/QtWebEngineProcess"
run "${install}" --uninstall
fresh
run "${install}" --prefix "${tmp}/a&b"
grep -Fq '/a&b/bin/plasma-impresario" flags=(unconfined)' "${profile}" || fail "a prefix with & was not written"
lacks "QtWebEngineProcess is missing"
run "${install}" --uninstall

for case in --no-apparmor --without-webengine --build-only unsafe; do
  rm -f -- "${profile}"
  fresh
  prefix="${tmp}/install"
  option="${case}"
  if [[ "${case}" == unsafe ]]; then
    prefix="${tmp}/one,two"
    option="--debug"
  fi
  run "${install}" "${option}" --prefix "${prefix}"
  [[ ! -e "${profile}" ]] || fail "a profile was installed with ${case}"
  not_called "^apparmor_parser"
done
has "cannot write an AppArmor profile"
fresh
run "${install}" --no-apparmor --prefix "${tmp}/install"
has "--no-apparmor was given"

rm "${tmp}/bin/apparmor_parser"
if ! command -v apparmor_parser >/dev/null; then
  fresh
  run env PATH="${tmp}/bin:/usr/bin:/bin" "${install}" --prefix "${tmp}/install"
  has "apparmor_parser is missing"
  [[ ! -e "${profile}" ]] || fail "a profile was written without apparmor_parser"
fi
printf '0\n' > "${PLASMA_IMPRESARIO_USERNS_SYSCTL}"

# The older os-release override still works.
run env PLASMA_IMPRESARIO_OS_RELEASE= PLASMA_MAIL_OS_RELEASE="${tmp}/os-release" "${install}" --deps
has "pacman -S --needed"

echo "Installer checks passed."
