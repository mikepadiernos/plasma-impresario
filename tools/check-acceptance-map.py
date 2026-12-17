#!/usr/bin/env python3
# Copyright (C) 2026 Plasma Impresario contributors
# SPDX-License-Identifier: GPL-2.0-or-later
"""Keep every ctest entry inside exactly one refinement area.

docs/refinements/acceptance.md gives each M13 subsection a heading such as

    ### M13.01: Cross-product quality

followed by a ctest command whose -R argument selects that area's tests:

    ctest --test-dir build -R '^test_(WorkflowInventory|...)$'

The check lists the entries of a build directory with ctest -N and fails when
an entry matches no area or more than one, so that a new test cannot be added
without deciding which refinement area it guards. An area that matches nothing
in this build is reported but does not fail, because optional dependencies
turn whole groups of tests off.

With --results JUNIT, it prints each area's offscreen result from a ctest
--output-junit file instead, for the results table in the same document. Given
--build-dir as well, entries missing from the file, such as those left out
with -E, are reported as not run.

Usage:
    tools/check-acceptance-map.py --map FILE --ctest CTEST --build-dir DIR
    tools/check-acceptance-map.py --map FILE --results JUNIT [--build-dir DIR]
"""

import argparse
import re
import subprocess
import sys
import xml.etree.ElementTree as ElementTree

AREA_HEADING = re.compile(r"^### (M13\.\d\d): (.+?)\s*$")
AREA_COMMAND = re.compile(r"^ctest .*-R '([^']+)'")
LISTED_TEST = re.compile(r"^\s*Test\s+#\d+: (\S+)")


def read_areas(path):
    areas = []
    current = None
    with open(path, encoding="utf-8") as document:
        for line in document:
            heading = AREA_HEADING.match(line)
            if heading:
                current = {
                    "id": heading.group(1),
                    "name": heading.group(2),
                    "pattern": None,
                }
                areas.append(current)
                continue
            command = AREA_COMMAND.match(line)
            if command and current and current["pattern"] is None:
                current["pattern"] = re.compile(command.group(1))
    missing = [area["id"] for area in areas if area["pattern"] is None]
    if not areas or missing:
        sys.exit(f"{path}: no ctest -R command for {', '.join(missing) or 'any area'}")
    return areas


def listed_tests(ctest, build_dir):
    output = subprocess.run(
        [ctest, "-N"], cwd=build_dir, check=True, capture_output=True, text=True
    ).stdout
    return [
        match.group(1) for match in map(LISTED_TEST.match, output.splitlines()) if match
    ]


def areas_of(test, areas):
    return [area for area in areas if area["pattern"].search(test)]


def check(areas, tests):
    failures = 0
    for test in tests:
        owners = areas_of(test, areas)
        if not owners:
            print(f"{test}: belongs to no refinement area")
            failures += 1
        elif len(owners) > 1:
            names = ", ".join(area["id"] for area in owners)
            print(f"{test}: belongs to several refinement areas: {names}")
            failures += 1
    for area in areas:
        if not any(area["pattern"].search(test) for test in tests):
            print(f"note: {area['id']} {area['name']} has no test in this build")
    print(f"{len(tests)} ctest entries, {len(areas)} areas, {failures} problems")
    return 1 if failures else 0


def results(areas, junit, tests):
    root = ElementTree.parse(junit).getroot()
    statuses = dict.fromkeys(tests, "excluded")
    statuses.update((case.get("name"), case.get("status")) for case in root.iter("testcase"))
    for area in areas:
        names = sorted(name for name in statuses if area["pattern"].search(name))
        passed = [name for name in names if statuses[name] == "run"]
        failed = [name for name in names if statuses[name] == "fail"]
        other = [name for name in names if statuses[name] not in ("run", "fail")]
        line = f"{area['id']} {area['name']}: {len(passed)} of {len(names)} passed"
        if failed:
            line += "; failed: " + ", ".join(failed)
        if other:
            line += "; not run: " + ", ".join(other)
        print(line)
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--map", required=True, help="docs/refinements/acceptance.md")
    parser.add_argument("--ctest", default="ctest", help="ctest executable")
    parser.add_argument("--build-dir", help="configured build directory to list")
    parser.add_argument("--results", help="ctest --output-junit file to summarize")
    arguments = parser.parse_args()

    areas = read_areas(arguments.map)
    tests = listed_tests(arguments.ctest, arguments.build_dir) if arguments.build_dir else []
    if arguments.results:
        return results(areas, arguments.results, tests)
    if not arguments.build_dir:
        parser.error("--build-dir or --results is required")
    return check(areas, tests)


if __name__ == "__main__":
    sys.exit(main())
