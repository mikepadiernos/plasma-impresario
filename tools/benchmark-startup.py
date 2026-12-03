#!/usr/bin/env python3
# Copyright (C) 2026 Plasma Impresario contributors
# SPDX-License-Identifier: GPL-2.0-or-later
"""Measure how long Plasma Impresario takes to start and to open its settings.

Each run starts the application with an isolated home folder, offscreen, with
IMPRESARIO_STARTUP_TRACE naming a trace file and IMPRESARIO_STARTUP_TRACE_EXIT=1.
The application then writes timing marks (src/UiUtils/StartupTrace.h), opens
the settings twice and quits by itself. Times are measured from just before
the process was started, on the monotonic clock which the marks also use, so
this works on Linux only.

Cold runs start from a fresh profile every time: no cache, no saved state, no
compiled shaders or font caches in the home folder. Warm runs reuse one profile
after a priming run. Neither empties the operating system's file cache unless
/proc/sys/vm/drop_caches can be written, which needs root outside a container;
the report says which applied.

The profile has one IMAP account which starts offline, so no network is used.
A private D-Bus session bus is started when dbus-daemon is available, so that
an instance running on the desktop is never reused; the report says whether
one was used.

    tools/benchmark-startup.py --app build/plasma-impresario
    tools/benchmark-startup.py --app build/plasma-impresario --runs 20 --mode warm
    tools/benchmark-startup.py --app build/plasma-impresario --runs 1 --check   # smoke test
    tools/benchmark-startup.py --app build/plasma-impresario --budgets          # fail over budget
"""

import argparse
import json
import os
import platform
import shutil
import statistics
import subprocess
import sys
import tempfile
import time

# The marks in the order the application writes them, see src/Gui/main.cpp and src/Gui/StartupProbe.cpp
MARKS = [
    "main",
    "application",
    "window-constructed",
    "window-shown",
    "window-exposed",
    "window-ready",
    "settings-requested",
    "settings-exposed",
    "settings-ready",
    "settings-again-requested",
    "settings-again-exposed",
    "settings-again-ready",
    "quit",
]

# (label, from, to); from None means from just before the process was started
PHASES = [
    ("Process start to main()", None, "main"),
    ("Process start to application", None, "application"),
    ("Process start to window constructed", None, "window-constructed"),
    ("Process start to window exposed", None, "window-exposed"),
    ("Process start to window ready", None, "window-ready"),
    ("Settings, first open", "settings-requested", "settings-ready"),
    ("Settings, second open", "settings-again-requested", "settings-again-ready"),
]

# Medians allowed with --budgets, several times the baseline in docs/quality/performance.md so that slower machines pass
BUDGETS = {
    "Process start to window ready": 2000,
    "Settings, first open": 500,
    "Settings, second open": 250,
}
MEMORY_BUDGETS = {
    "Resident memory, window ready": 300,
}

MEMORY = [
    ("Resident memory, window ready", "window-ready"),
    ("Resident memory, settings opened", "settings-ready"),
    ("Resident memory, before quitting", "quit"),
]


def write_profile(home):
    config = os.path.join(home, ".config", "flaska.net")
    os.makedirs(config)
    with open(os.path.join(config, "trojita.conf"), "w") as f:
        f.write(
            "[accounts]\nids=account-1\nactive=account-1\nnext=2\nnames\\account-1=Benchmark\n\n"
            "[accountPasswords]\naccount-1\\imap=benchmark\n\n"
            "[plugin]\npassword=cleartextpassword\n"
        )
    with open(os.path.join(config, "trojita-account-1.conf"), "w") as f:
        # Offline from the start, on a port nothing listens on, so that no run waits for the network
        f.write(
            "[General]\nimap.method=TCP\nimap.host=127.0.0.1\nimap.port=9\n"
            "imap.auth.user=benchmark@example.test\nimap.startmode=OFFLINE\nimap.needsNetwork=false\n"
            "imap.proxy.system=false\noffline.cache=memory\n\n"
            "[identities]\n1\\realName=Benchmark\n1\\address=benchmark@example.test\nsize=1\n"
        )


def drop_caches():
    """Empty the file cache if allowed; returns whether it was"""
    try:
        os.sync()
        with open("/proc/sys/vm/drop_caches", "w") as f:
            f.write("3\n")
        return True
    except OSError:
        return False


class SessionBus:
    """A private D-Bus session bus for the benchmark, if dbus-daemon is installed"""

    def __init__(self):
        self.process = None
        self.address = None

    def __enter__(self):
        daemon = shutil.which("dbus-daemon")
        if daemon:
            self.process = subprocess.Popen(
                [daemon, "--session", "--nofork", "--nopidfile", "--print-address=1"],
                stdout=subprocess.PIPE,
                stderr=subprocess.DEVNULL,
                text=True,
            )
            self.address = self.process.stdout.readline().strip() or None
        return self

    def __exit__(self, *exc):
        if self.process:
            self.process.terminate()
            self.process.wait()


def read_trace(path):
    marks = {}
    if not os.path.exists(path):
        return marks
    with open(path) as f:
        for row in f:
            fields = row.rstrip("\n").split("\t")
            if len(fields) == 3 and fields[0] not in marks:
                marks[fields[0]] = (int(fields[1]), int(fields[2]))
    return marks


def run_once(app, home, bus, timeout):
    trace = os.path.join(home, "startup-trace.tsv")
    if os.path.exists(trace):
        os.remove(trace)
    env = {
        "PATH": os.environ.get("PATH", "/usr/bin:/bin"),
        "LANG": os.environ.get("LANG", "C.UTF-8"),
        "HOME": home,
        "XDG_CONFIG_HOME": os.path.join(home, ".config"),
        "XDG_DATA_HOME": os.path.join(home, ".local", "share"),
        "XDG_CACHE_HOME": os.path.join(home, ".cache"),
        "XDG_STATE_HOME": os.path.join(home, ".local", "state"),
        "XDG_RUNTIME_DIR": os.path.join(home, "runtime"),
        "QT_QPA_PLATFORM": "offscreen",
        "QTWEBENGINE_CHROMIUM_FLAGS": "--disable-gpu",
        "QTWEBENGINE_DISABLE_SANDBOX": "1",
        "IMPRESARIO_STARTUP_TRACE": trace,
        "IMPRESARIO_STARTUP_TRACE_EXIT": "1",
    }
    os.makedirs(env["XDG_RUNTIME_DIR"], mode=0o700, exist_ok=True)
    if bus.address:
        env["DBUS_SESSION_BUS_ADDRESS"] = bus.address
    log = os.path.join(home, "startup.log")
    with open(log, "w") as output:
        started = time.monotonic_ns() // 1000
        process = subprocess.Popen(
            [app], env=env, stdout=output, stderr=subprocess.STDOUT
        )
        try:
            code = process.wait(timeout=timeout)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait()
            code = None
        finished = time.monotonic_ns() // 1000
    marks = read_trace(trace)
    result = {
        "exit": code,
        "total_ms": (finished - started) / 1000,
        "phases": {},
        "memory": {},
        "missing": [],
    }
    result["missing"] = [name for name in MARKS if name not in marks]
    times = [marks[name][0] for name in MARKS if name in marks]
    result["ordered"] = times == sorted(times) and all(t >= started for t in times)
    for label, start, end in PHASES:
        origin = started if start is None else marks.get(start, (None,))[0]
        if origin is not None and end in marks:
            result["phases"][label] = (marks[end][0] - origin) / 1000
    for label, name in MEMORY:
        if name in marks and marks[name][1] >= 0:
            result["memory"][label] = marks[name][1] / 1024
    if code != 0 or result["missing"]:
        with open(log) as f:
            result["log"] = f.read()[-4000:]
    return result


def summarise(runs, key):
    labels = PHASES if key == "phases" else MEMORY
    rows = []
    for label, *_ in labels:
        values = [run[key][label] for run in runs if label in run[key]]
        if values:
            rows.append(
                (
                    label,
                    statistics.median(values),
                    min(values),
                    max(values),
                    len(values),
                )
            )
    return rows


def print_mode(name, runs, dropped):
    print(f"\n{name}: {len(runs)} runs, file cache {'emptied' if dropped else 'warm'}")
    print(f"  {'Phase':<38} {'Median':>9} {'Min':>9} {'Max':>9}")
    for label, median, low, high, _ in summarise(runs, "phases"):
        print(f"  {label:<38} {median:>7.0f}ms {low:>7.0f}ms {high:>7.0f}ms")
    totals = [run["total_ms"] for run in runs]
    print(
        f"  {'Whole run, start to exit':<38} {statistics.median(totals):>7.0f}ms {min(totals):>7.0f}ms {max(totals):>7.0f}ms"
    )
    for label, median, low, high, _ in summarise(runs, "memory"):
        print(f"  {label:<38} {median:>7.1f}MB {low:>7.1f}MB {high:>7.1f}MB")


def problems(runs):
    found = []
    for index, run in enumerate(runs, 1):
        if run["exit"] != 0:
            found.append(f"run {index}: exit status {run['exit']}")
        if run["missing"]:
            found.append(f"run {index}: missing marks {', '.join(run['missing'])}")
        elif not run["ordered"]:
            found.append(f"run {index}: marks out of order")
        if "log" in run:
            found.append(f"run {index} output:\n{run['log']}")
    return found


def over_budget(mode, runs):
    found = []
    for label, median, *_ in summarise(runs, "phases"):
        if label in BUDGETS and median > BUDGETS[label]:
            found.append(f"{mode}: {label} median {median:.0f} ms, budget {BUDGETS[label]} ms")
    for label, median, *_ in summarise(runs, "memory"):
        if label in MEMORY_BUDGETS and median > MEMORY_BUDGETS[label]:
            found.append(f"{mode}: {label} median {median:.1f} MB, budget {MEMORY_BUDGETS[label]} MB")
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument(
        "--app",
        default="build/plasma-impresario",
        help="the application binary (default: build/plasma-impresario)",
    )
    parser.add_argument(
        "--runs", type=int, default=10, help="runs per mode (default: 10)"
    )
    parser.add_argument("--mode", choices=["cold", "warm", "both"], default="both")
    parser.add_argument(
        "--timeout", type=float, default=120, help="seconds before a run counts as hung"
    )
    parser.add_argument("--json", help="also write every run's figures to this file")
    parser.add_argument(
        "--check",
        action="store_true",
        help="fail unless every run wrote every mark and exited",
    )
    parser.add_argument("--budgets", action="store_true", help="fail when a median is over its budget")
    args = parser.parse_args()

    if not sys.platform.startswith("linux"):
        sys.exit(
            "The startup benchmark needs Linux: the marks use CLOCK_MONOTONIC and /proc"
        )
    app = os.path.abspath(args.app)
    if not os.access(app, os.X_OK):
        sys.exit(f"{args.app} is not an executable")

    report = {
        "app": app,
        "machine": platform.platform(),
        "cpus": os.cpu_count(),
        "modes": {},
    }
    with (
        tempfile.TemporaryDirectory(prefix="impresario-startup-") as work,
        SessionBus() as bus,
    ):
        report["session_bus"] = bool(bus.address)
        print(f"Application: {app}")
        print(f"Machine: {report['machine']}, {report['cpus']} CPUs")
        print(
            f"D-Bus session bus: {'private' if bus.address else 'none (dbus-daemon not found)'}"
        )
        modes = ["cold", "warm"] if args.mode == "both" else [args.mode]
        failures = []
        for mode in modes:
            runs = []
            dropped = True
            if mode == "warm":
                home = os.path.join(work, "warm")
                write_profile(home)
                run_once(app, home, bus, args.timeout)  # priming, not counted
            for index in range(args.runs):
                if mode == "cold":
                    home = os.path.join(work, f"cold-{index}")
                    write_profile(home)
                dropped = drop_caches() and dropped
                runs.append(run_once(app, home, bus, args.timeout))
            report["modes"][mode] = {"file_cache_emptied": dropped, "runs": runs}
            print_mode(mode.capitalize(), runs, dropped)
            failures += [f"{mode} {text}" for text in problems(runs)]
            if args.budgets:
                failures += over_budget(mode, runs)
    if args.json:
        with open(args.json, "w") as f:
            json.dump(report, f, indent=2)
    if failures:
        print("\n" + "\n".join(failures), file=sys.stderr)
        if args.check or args.budgets:
            sys.exit(1)
    else:
        if args.check:
            print("\nEvery run wrote every mark and exited normally")
        if args.budgets:
            print("Every median is within its budget")


if __name__ == "__main__":
    main()
