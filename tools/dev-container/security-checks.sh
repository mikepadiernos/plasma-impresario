#!/bin/sh
# Run the M13 security checks on the checked-out commit: binary hardening of a
# default build, then clang-tidy's security and bug-prone checks, cppcheck and
# flawfinder. Missing hardening or an analyzer that cannot run fails the
# checks; analyzer findings are reported for review, because most of them need
# a person to judge them. See docs/quality/security-review.md.
#
# Usage: tools/dev-container/run.sh sh tools/dev-container/security-checks.sh
#
# The build goes to build-security and the reports to build-security-checks.
# PLASMA_SECURITY_JOBS sets the build and analysis jobs (3).
# PLASMA_SECURITY_TIDY=0, PLASMA_SECURITY_CPPCHECK=0 or
# PLASMA_SECURITY_FLAWFINDER=0 skips an analyzer; the checks then report
# themselves incomplete. cppcheck and flawfinder are installed with dnf when
# they are missing.

set -u

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
jobs=${PLASMA_SECURITY_JOBS:-3}
build=build-security
out=build-security-checks

cd "$root"
mkdir -p "$out"
results=
status=0
incomplete=0

check() {
    check_name=$1
    shift
    echo "== $check_name"
    if "$@"; then
        results="$results
pass  $check_name"
    else
        results="$results
FAIL  $check_name"
        status=1
    fi
}

skip() {
    echo "== $1 (skipped)"
    results="$results
skip  $1"
    incomplete=1
}

# The default build type with the default options, as install.sh builds it
build_app() {
    cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DBUILD_TESTING=OFF \
        -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
        -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache \
        > "$out/configure.txt" 2>&1 || { tail -n 20 "$out/configure.txt"; return 1; }
    cmake --build "$build" -j "$jobs" > "$out/build.txt" 2>&1 || { tail -n 20 "$out/build.txt"; return 1; }
}

# Every ELF file of the build: the application, its plugins and the Plasma
# widget plugin. Fortified calls are counted, not required, because many
# objects call no function that _FORTIFY_SOURCE checks.
hardening() {
    printf '%-60s %-4s %-5s %-4s %-3s %-6s %s\n' file pie relro now nx canary fortified > "$out/hardening.txt"
    failed=0
    for f in $(find "$build" \( -name CMakeFiles -prune \) -o -type f \( -name plasma-impresario -o -name '*.so' \) -print | sort); do
        readelf -hW "$f" > /dev/null 2>&1 || continue
        type=$(readelf -hW "$f" | sed -n 's/^ *Type: *\([A-Z]*\).*/\1/p')
        segments=$(readelf -lW "$f")
        dynamic=$(readelf -dW "$f")
        symbols=$(readelf --dyn-syms -W "$f")
        pie=no; [ "$type" = DYN ] && pie=yes
        relro=no; printf '%s\n' "$segments" | grep -q GNU_RELRO && relro=yes
        now=no; printf '%s\n' "$dynamic" | grep -qE 'BIND_NOW|FLAGS.* NOW' && now=yes
        nx=no; [ "$(printf '%s\n' "$segments" | awk '$1 == "GNU_STACK" { print $7 }')" = RW ] && nx=yes
        canary=no; printf '%s\n' "$symbols" | grep -q '__stack_chk_fail' && canary=yes
        fortified=$(printf '%s\n' "$symbols" | grep -oE '__[a-z0-9_]+_chk\b' | grep -cv '__stack_chk')
        printf '%-60s %-4s %-5s %-4s %-3s %-6s %s\n' "${f#"$build"/}" "$pie" "$relro" "$now" "$nx" "$canary" "$fortified" >> "$out/hardening.txt"
        case "$pie$relro$now$nx" in
            yesyesyesyes) ;;
            *) failed=1 ;;
        esac
        [ "$(basename "$f")" = plasma-impresario ] && [ "$canary" = no ] && failed=1
    done
    cat "$out/hardening.txt"
    [ "$(wc -l < "$out/hardening.txt")" -gt 1 ] && [ "$failed" = 0 ]
}

# Memory, string, integer and API misuse checks; style checks are left out
tidy_checks='-*,clang-analyzer-security.*,clang-analyzer-unix.*,clang-analyzer-core.*,clang-analyzer-cplusplus.*,clang-analyzer-optin.portability.UnixAPI,cert-env33-c,cert-err34-c,cert-msc30-c,cert-msc50-cpp,cert-msc51-cpp,cert-flp30-c,cert-str34-c,cert-oop57-cpp,bugprone-unsafe-functions,bugprone-not-null-terminated-result,bugprone-signed-char-misuse,bugprone-sizeof-expression,bugprone-suspicious-memset-usage,bugprone-misplaced-widening-cast,bugprone-string-constructor,bugprone-suspicious-string-compare,bugprone-too-small-loop-variable,bugprone-integer-division,bugprone-suspicious-memory-comparison,bugprone-posix-return,bugprone-bad-signal-to-kill-thread,bugprone-spuriously-wake-up-functions,bugprone-unchecked-optional-access,bugprone-dangling-handle,bugprone-use-after-move,bugprone-undefined-memory-manipulation,bugprone-sizeof-container,bugprone-incorrect-roundings,bugprone-misplaced-pointer-arithmetic-in-alloc,bugprone-string-literal-with-embedded-nul,bugprone-narrowing-conversions'

tidy() {
    run-clang-tidy -p "$build" -j "$jobs" -quiet -checks="$tidy_checks" \
        -extra-arg=-Wno-unknown-warning-option -extra-arg=-Wno-unused-command-line-argument \
        "^$root/src/" > "$out/clang-tidy-raw.txt" 2>&1
    grep -E '^/.*: (warning|error): .*\[[A-Za-z0-9.,-]+\]$' "$out/clang-tidy-raw.txt" \
        | sed -e "s|^$root/||" | sort -u > "$out/clang-tidy.txt"
    echo "$(wc -l < "$out/clang-tidy.txt") findings"
    sed -E 's/.*\[([A-Za-z0-9.,-]+)\]$/\1/' "$out/clang-tidy.txt" | sort | uniq -c | sort -rn
    grep -v 'bugprone-narrowing-conversions' "$out/clang-tidy.txt"
    grep -q 'Running clang-tidy' "$out/clang-tidy-raw.txt"
}

install_tools() {
    for tool in "$@"; do
        command -v "$tool" > /dev/null && continue
        dnf -y -q install --setopt=install_weak_deps=False "$tool" > "$out/install-$tool.txt" 2>&1 || return 1
    done
}

# The project's own sources only; analyzer errors such as an unknown macro mean
# a file was not fully checked and are listed separately
cppcheck_run() {
    install_tools cppcheck || { echo "cannot install cppcheck"; return 1; }
    python3 - "$build" "$root" "$out" <<'PY'
import json, sys
build, root, out = sys.argv[1:]
db = [e for e in json.load(open(f'{build}/compile_commands.json')) if e['file'].startswith(f'{root}/src/')]
json.dump(db, open(f'{out}/compile_commands-src.json', 'w'))
print(len(db), 'translation units')
PY
    cppcheck --version
    start=$(date +%s)
    cppcheck --project="$out/compile_commands-src.json" --library=qt -j "$jobs" --enable=warning,portability \
        --inline-suppr --suppress=missingIncludeSystem --suppress='*:/usr/*' \
        --suppress="*:$root/$build/*" --suppress="*:$build/*" \
        --template='{file}:{line}:{column}: {severity}: {message} [{id}]' --quiet 2> "$out/cppcheck-raw.txt"
    echo "$(($(date +%s) - start)) s"
    grep -E '\[[A-Za-z0-9_]+\]$' "$out/cppcheck-raw.txt" | sed -e "s|^$root/||" | sort -u > "$out/cppcheck.txt"
    grep -E '\[(unknownMacro|internalAstError|syntaxError|preprocessorErrorDirective|cppcheckError)\]$' \
        "$out/cppcheck.txt" > "$out/cppcheck-not-checked.txt"
    echo "$(wc -l < "$out/cppcheck.txt") findings, $(wc -l < "$out/cppcheck-not-checked.txt") files not fully checked"
    sed -E 's/.*\[([A-Za-z0-9_]+)\]$/\1/' "$out/cppcheck.txt" | sort | uniq -c | sort -rn
    cat "$out/cppcheck-not-checked.txt"
}

# A lexical scan for risky C functions, level 3 and above
flawfinder_run() {
    install_tools flawfinder || { echo "cannot install flawfinder"; return 1; }
    flawfinder --version
    flawfinder --minlevel=3 --columns --quiet --dataonly src > "$out/flawfinder.txt" 2>&1 || return 1
    echo "$(grep -c '^src/' "$out/flawfinder.txt") findings"
    grep -oE '\[[0-9]\] \([a-z]+\) [a-zA-Z_0-9]+' "$out/flawfinder.txt" | sort | uniq -c | sort -rn
}

{
    echo "commit $(git rev-parse HEAD)$(git diff --quiet HEAD || echo ' with local changes')"
    grep -E '^(NAME|VERSION_ID)=' /etc/os-release
    uname -m
    for tool in cmake g++ clang-tidy readelf; do
        printf '%s: ' "$tool"
        "$tool" --version 2>&1 | grep -m 1 -E '[0-9]+\.[0-9]+'
    done
} > "$out/environment.txt"
cat "$out/environment.txt"

check "Build" build_app
if [ "$status" != 0 ]; then
    echo "== Security checks$results" | tee "$out/summary.txt"
    exit 1
fi
check "Binary hardening" hardening
if [ "${PLASMA_SECURITY_TIDY:-1}" != 0 ]; then
    check "clang-tidy" tidy
else
    skip "clang-tidy"
fi
if [ "${PLASMA_SECURITY_CPPCHECK:-1}" != 0 ]; then
    check "cppcheck" cppcheck_run
else
    skip "cppcheck"
fi
if [ "${PLASMA_SECURITY_FLAWFINDER:-1}" != 0 ]; then
    check "flawfinder" flawfinder_run
else
    skip "flawfinder"
fi

echo "== Security checks$results" | tee "$out/summary.txt"
if [ "$status" != 0 ]; then
    echo "== Failed" | tee -a "$out/summary.txt"
    exit 1
fi
if [ "$incomplete" != 0 ]; then
    echo "== Incomplete" | tee -a "$out/summary.txt"
    exit 2
fi
echo "== Passed (findings are listed for review in $out)" | tee -a "$out/summary.txt"
