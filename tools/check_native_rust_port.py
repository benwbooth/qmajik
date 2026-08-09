#!/usr/bin/env python3
"""Report native Rust coverage against the compiled 64-bit C modules.

Rust implementations opt in with a line of the form
``// @c-function function_name``. The modern C object files provide the
authoritative per-translation-unit symbol list, so inactive preprocessor
branches and duplicated recovered fragments cannot inflate the denominator.
"""

from __future__ import annotations

import argparse
import json
import pathlib
import re
import subprocess
import sys


ROOT = pathlib.Path(__file__).resolve().parents[1]
OBJECTS = ROOT / "recomp" / "build" / "modern64-game" / "objects"
RUST_SOURCE = ROOT / "crates" / "native-game" / "src"
UNITS = [
    "gameinit", "mapall", "cellrm", "worldsys", "actorsys", "menuall",
    "commands", "itemcmd", "typeall", "statall", "effacts", "navall",
    "fightall", "itemall", "poolmem", "parley", "display", "statview",
    "deitysys",
]
ANNOTATION = re.compile(r"(?m)^\s*//\s*@c-function\s+([A-Za-z_]\w*)\s*$")


def object_functions(unit: str) -> set[str]:
    path = OBJECTS / f"{unit}.o"
    if not path.exists():
        raise SystemExit(
            f"missing {path.relative_to(ROOT)}; run "
            "`nix develop path:.#modern64-c -c tools/build_modern64_c.sh`"
        )
    result = subprocess.run(
        ["nm", "-g", "--defined-only", path],
        check=True,
        text=True,
        stdout=subprocess.PIPE,
    )
    functions = set()
    for line in result.stdout.splitlines():
        fields = line.split()
        if len(fields) == 3 and fields[1] in {"T", "t"}:
            functions.add(fields[2])
    return functions


def rust_functions(unit: str) -> list[str]:
    path = RUST_SOURCE / f"{unit}.rs"
    if not path.exists():
        return []
    return ANNOTATION.findall(path.read_text())


def audit() -> dict[str, object]:
    units = []
    total_c = 0
    total_rust = 0
    errors = []
    seen: dict[str, str] = {}
    for unit in UNITS:
        c_functions = object_functions(unit)
        annotations = rust_functions(unit)
        rust_set = set(annotations)
        duplicates = sorted({name for name in annotations if annotations.count(name) > 1})
        unknown = sorted(rust_set - c_functions)
        for name in rust_set:
            previous = seen.setdefault(name, unit)
            if previous != unit:
                errors.append(f"{name} is claimed by both {previous} and {unit}")
        if duplicates:
            errors.append(f"{unit}: duplicate annotations: {', '.join(duplicates)}")
        if unknown:
            errors.append(f"{unit}: not defined by C object: {', '.join(unknown)}")
        translated = rust_set & c_functions
        missing = c_functions - translated
        total_c += len(c_functions)
        total_rust += len(translated)
        units.append(
            {
                "unit": unit,
                "translated": len(translated),
                "total": len(c_functions),
                "missing": sorted(missing),
            }
        )
    return {
        "schema": 1,
        "translated": total_rust,
        "total": total_c,
        "complete": total_rust == total_c and not errors,
        "errors": errors,
        "units": units,
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--json", action="store_true")
    parser.add_argument("--require-complete", action="store_true")
    args = parser.parse_args()
    report = audit()
    if args.json:
        print(json.dumps(report, indent=2))
    else:
        for unit in report["units"]:
            print(
                f"{unit['unit']:<10} "
                f"{unit['translated']:>3}/{unit['total']:<3} translated"
            )
        print(f"total      {report['translated']}/{report['total']} translated")
        for error in report["errors"]:
            print(f"error: {error}", file=sys.stderr)
    if report["errors"]:
        return 1
    if args.require_complete and not report["complete"]:
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
