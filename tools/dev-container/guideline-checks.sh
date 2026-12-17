#!/bin/sh
# Run the M13 guideline checks on the checked-out commit: clang-tidy's C++ Core
# Guidelines checks and clazy's Qt checks at the levels KDE recommends, and on
# request GCC's static analyzer, over the same default build that
# security-checks.sh reads. The checks fail only
# when an analyzer cannot run; findings are counted per check and per source
# tree for classification. See docs/quality/static-analysis.md.
#
# Usage: tools/dev-container/run.sh sh tools/dev-container/guideline-checks.sh
#
# The build goes to build-security and the reports to build-guideline-checks.
# PLASMA_GUIDELINE_JOBS sets the build and analysis jobs (3).
# PLASMA_GUIDELINE_CLAZY_CHECKS replaces clazy's check list (level0,level1).
# PLASMA_GUIDELINE_TIDY=0 or PLASMA_GUIDELINE_CLAZY=0 skips an analyzer; the
# checks then report themselves incomplete. clazy is installed with dnf when it
# is missing.
# PLASMA_GUIDELINE_FANALYZER=1 adds GCC's -fanalyzer, which is off by default:
# it takes about 11 minutes with two jobs, and some units exceed its limits.
# PLASMA_GUIDELINE_FANALYZER_MEMORY sets each unit's memory limit in KiB
# (3000000) and PLASMA_GUIDELINE_FANALYZER_TIMEOUT its time limit in seconds
# (600); units that exceed them are listed as not analyzed.

set -u

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
jobs=${PLASMA_GUIDELINE_JOBS:-3}
build=build-security
out=build-guideline-checks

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
    python3 - "$build" "$root" "$out" <<'PY'
import json, sys
build, root, out = sys.argv[1:]
db = [e for e in json.load(open(f'{build}/compile_commands.json')) if e['file'].startswith(f'{root}/src/')]
with open(f'{out}/units.txt', 'w') as f:
    f.write(''.join(e['file'] + '\n' for e in db))
print(len(db), 'translation units')
PY
}

# Paths relative to the checkout, with "dir/../" removed, so a header reached
# through different include paths is reported once
normalize() {
    python3 -c '
import os, re, sys
root = sys.argv[1] + "/"
for line in sys.stdin:
    m = re.match(r"([^:]+)(:.*)", line)
    if not m:
        continue
    path = os.path.normpath(m.group(1))
    if path.startswith(root):
        path = path[len(root):]
    sys.stdout.write(path + m.group(2) + "\n")
' "$root" | grep '^src/' | sort -u
}

# Counts per check, then per check and top-level source tree
summarize() {
    report=$1
    echo "$(wc -l < "$report") findings"
    sed -E 's/.*\[([A-Za-z0-9.,_-]+)\]$/\1/' "$report" | sort | uniq -c | sort -rn > "$report.checks"
    sed -E 's|^src/([^/:]+)[/:].*\[([A-Za-z0-9.,_-]+)\]$|\2 \1|' "$report" | sort | uniq -c \
        | sort -k2,2 -k1,1rn > "$report.trees"
    cat "$report.checks"
}

# Every Core Guidelines check; the classification decides which apply
tidy() {
    run-clang-tidy -p "$build" -j "$jobs" -quiet -checks='-*,cppcoreguidelines-*' \
        -header-filter="^$root/src/" \
        -extra-arg=-Wno-unknown-warning-option -extra-arg=-Wno-unused-command-line-argument \
        "^$root/src/" > "$out/clang-tidy-raw.txt" 2>&1
    grep -E '^/.*: (warning|error): .*\[[A-Za-z0-9.,-]+\]$' "$out/clang-tidy-raw.txt" \
        | grep -v "^$root/$build/" | normalize > "$out/clang-tidy.txt"
    summarize "$out/clang-tidy.txt"
    grep -q 'Running clang-tidy' "$out/clang-tidy-raw.txt"
}

install_tools() {
    for tool in "$@"; do
        command -v "$tool" > /dev/null && continue
        dnf -y -q install --setopt=install_weak_deps=False "$tool" > "$out/install-$tool.txt" 2>&1 || return 1
    done
}

# clazy's level0 and level1 checks, the levels its documentation recommends
# for every Qt project; generated moc and ui files are skipped
clazy_run() {
    command -v clazy-standalone > /dev/null || install_tools clazy || { echo "cannot install clazy"; return 1; }
    rpm -q clazy 2> /dev/null || clazy-standalone --version | grep -m 1 -E '[0-9]+\.[0-9]+'
    CLAZY_CHECKS=${PLASMA_GUIDELINE_CLAZY_CHECKS:-level0,level1}
    export CLAZY_CHECKS
    echo "checks: $CLAZY_CHECKS"
    start=$(date +%s)
    # One process per unit, so a clazy crash leaves the other units checked
    rm -f "$out/clazy-crashed.txt"
    export build root out
    xargs -P "$jobs" -n 1 sh -c 'clazy-standalone -p "$build" -checks="$CLAZY_CHECKS" \
        -header-filter="^$root/src/" -ignore-dirs="$root/$build" \
        -extra-arg=-Wno-unknown-warning-option -extra-arg=-Wno-unused-command-line-argument \
        "$0" > "$out/clazy-unit-$$.txt" 2>&1
        code=$?
        [ "$code" -gt 1 ] && echo "${0#"$root"/} exit $code" >> "$out/clazy-crashed.txt"
        cat "$out/clazy-unit-$$.txt"; rm -f "$out/clazy-unit-$$.txt"; exit 0' \
        < "$out/units.txt" > "$out/clazy-raw.txt" 2>&1
    touch "$out/clazy-crashed.txt"
    echo "$(($(date +%s) - start)) s"
    grep -E '^/.*: warning: .*\[-Wclazy-[a-z0-9-]+\]$' "$out/clazy-raw.txt" \
        | grep -v "^$root/$build/" | sed -e 's/\[-Wclazy-\([a-z0-9-]*\)\]$/[clazy-\1]/' \
        | normalize > "$out/clazy.txt"
    grep -E '^/.*: (fatal )?error: ' "$out/clazy-raw.txt" | sed -e "s|^$root/||" | sort -u > "$out/clazy-errors.txt"
    summarize "$out/clazy.txt"
    echo "$(cut -d: -f1 "$out/clazy-errors.txt" | sort -u | wc -l) files with errors," \
        "$(wc -l < "$out/clazy-crashed.txt") units not checked because clazy crashed"
    cat "$out/clazy-crashed.txt"
    [ "$(wc -l < "$out/units.txt")" -gt 0 ]
}

# GCC's static analyzer, one process per unit with bounded memory and time, so
# that a unit the analyzer cannot finish leaves the others analyzed
fanalyzer() {
    units=$out/fanalyzer-units
    rm -rf "$units"
    mkdir -p "$units"
    python3 - "$build" "$root" "$units" "${PLASMA_GUIDELINE_FANALYZER_MEMORY:-3000000}" \
        "${PLASMA_GUIDELINE_FANALYZER_TIMEOUT:-600}" "$out/units.txt" <<'PY' || return 1
import json, shlex, sys
build, root, units, memory, timeout, wanted = sys.argv[1:]
wanted = set(open(wanted).read().split())
n = 0
for e in json.load(open(f'{build}/compile_commands.json')):
    if e['file'] not in wanted:
        continue
    args = e['arguments'] if 'arguments' in e else shlex.split(e['command'])
    if args[0].endswith('ccache'):
        args = args[1:]
    kept, skip = [], False
    for a in args:
        if skip:
            skip = False
        elif a == '-o':
            skip = True
        else:
            kept.append(a)
    n += 1
    name = e['file'][len(root) + 1:]
    with open(f'{units}/{n:04d}.sh', 'w') as f:
        f.write(f'exec 2>&1\ncd {shlex.quote(e["directory"])}\nulimit -v {memory}\n'
                f'timeout {timeout} {shlex.join(kept)} -fanalyzer -o /dev/null\n'
                f'code=$?\n[ "$code" = 0 ] || echo "{name} exit $code" >&3\n')
print(n, 'translation units')
PY
    start=$(date +%s)
    ls "$units"/*.sh | xargs -P "$jobs" -n 1 sh -c 'sh "$0" > "$0.log" 3> "$0.err"; exit 0'
    echo "$(($(date +%s) - start)) s"
    cat "$units"/*.log > "$out/fanalyzer-raw.txt"
    cat "$units"/*.err > "$out/fanalyzer-incomplete.txt"
    grep -E '^/.*: warning: .*\[-Wanalyzer-[a-z0-9-]+\]$' "$out/fanalyzer-raw.txt" \
        | grep -v "^$root/$build/" | sed -e 's/\[-W\(analyzer-[a-z0-9-]*\)\]$/[\1]/' \
        | normalize > "$out/fanalyzer.txt"
    summarize "$out/fanalyzer.txt"
    echo "$(wc -l < "$out/fanalyzer-incomplete.txt") units not analyzed (exit 1: out of memory, 124: out of time, 139: crashed at the memory limit)"
    cat "$out/fanalyzer-incomplete.txt"
    [ "$(wc -l < "$out/fanalyzer-incomplete.txt")" -lt "$(wc -l < "$out/units.txt")" ]
}

{
    echo "commit $(git rev-parse HEAD)$(git diff --quiet HEAD || echo ' with local changes')"
    grep -E '^(NAME|VERSION_ID)=' /etc/os-release
    uname -m
    for tool in cmake g++ clang-tidy; do
        printf '%s: ' "$tool"
        "$tool" --version 2>&1 | grep -m 1 -E '[0-9]+\.[0-9]+'
    done
} > "$out/environment.txt"
cat "$out/environment.txt"

check "Build" build_app
if [ "$status" != 0 ]; then
    echo "== Guideline checks$results" | tee "$out/summary.txt"
    exit 1
fi
if [ "${PLASMA_GUIDELINE_TIDY:-1}" != 0 ]; then
    check "clang-tidy Core Guidelines" tidy
else
    skip "clang-tidy Core Guidelines"
fi
if [ "${PLASMA_GUIDELINE_CLAZY:-1}" != 0 ]; then
    check "clazy" clazy_run
else
    skip "clazy"
fi
if [ "${PLASMA_GUIDELINE_FANALYZER:-0}" != 0 ]; then
    check "GCC -fanalyzer" fanalyzer
fi

echo "== Guideline checks$results" | tee "$out/summary.txt"
if [ "$status" != 0 ]; then
    echo "== Failed" | tee -a "$out/summary.txt"
    exit 1
fi
if [ "$incomplete" != 0 ]; then
    echo "== Incomplete" | tee -a "$out/summary.txt"
    exit 2
fi
echo "== Passed (findings are listed for review in $out)" | tee -a "$out/summary.txt"
