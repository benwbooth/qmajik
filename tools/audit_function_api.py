#!/usr/bin/env python3
"""Audit canonical function ownership and generated Turbo C call APIs."""

from __future__ import annotations

import collections
import pathlib
import re
import sys


ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE_ROOT = ROOT / "recomp" / "source"
API_HEADERS = [
    "initapi.h", "mapapi.h", "cellapi.h", "wrldapi.h", "actapi.h",
    "menuapi.h", "cmdapi.h", "itcapi.h", "typeapi.h", "effapi.h",
    "efxapi.h", "navapi.h", "cmbtapi.h", "itemapi.h", "poolapi.h",
    "parlapi.h", "dspapi.h", "statapi.h", "godapi.h",
    "legstr.h", "leglen.h",
]
UNIT_CALL_HEADERS = {
    "gameinit": "gicall.h", "mapall": "mapcall.h",
    "cellrm": "cellcall.h", "worldsys": "wldcall.h",
    "actorsys": "actcall.h", "menuall": "mnucall.h",
    "commands": "cmdcall.h", "itemcmd": "itccall.h",
    "typeall": "typcall.h", "statall": "stacall.h",
    "effacts": "efxcall.h", "navall": "navcall.h",
    "fightall": "cmbcall.h", "itemall": "itmcall.h",
    "poolmem": "polcall.h", "parley": "prlcall.h",
    "display": "dspcall.h", "statview": "stvcall.h",
    "deitysys": "godcall.h",
}

COMMENT_RE = re.compile(r"/\*.*?\*/", re.S)
DEFINITION_RE = re.compile(
    r"(?m)^([A-Za-z_][A-Za-z0-9_ \t]*"
    r"(?:\*+[A-Za-z0-9_ \t]*)*[A-Za-z_][A-Za-z0-9_]*"
    r"\s*\([^;{}]*?\))\s*\r?\n"
    r"(?:((?:[^#{}]*?;\s*\r?\n)+))?\{"
)
EXTERN_FUNCTION_RE = re.compile(
    r"(?ms)^extern[ \t]+([^;]+?(?:\([^;]*?\))[^;]*?)"
    r"[ \t]*;[ \t]*(?:/\*[^\r\n]*\*/[ \t]*)?\r?$"
)
DIRECT_FUNCTION_RE = re.compile(r"^[^()]*?\b([A-Za-z_]\w*)\s*\(")
MACRO_PROTOTYPE_RE = re.compile(
    r"(?m)^[A-Za-z_][^;{}#\r\n]*?\b([A-Za-z_]\w*)"
    r"[ \t]+QMAJIK_CALL_PARAMS\s*\([^;{}]*\)\s*;[ \t]*\r?$"
)
DIRECT_PROTOTYPE_RE = re.compile(
    r"(?m)^[A-Za-z_][^;{}#\r\n]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)"
    r"\s*;[ \t]*\r?$"
)


def mask_comments(text: str) -> str:
    return COMMENT_RE.sub(
        lambda match: "".join("\n" if char == "\n" else " "
                              for char in match.group()),
        text,
    )


def function_name(declaration: str) -> str | None:
    match = DIRECT_FUNCTION_RE.match(" ".join(declaration.split()))
    return match.group(1) if match else None


def definition_sites() -> dict[str, list[pathlib.Path]]:
    sites: dict[str, list[pathlib.Path]] = collections.defaultdict(list)
    for source in sorted(SOURCE_ROOT.glob("*.c")):
        text = mask_comments(source.read_text(errors="surrogateescape"))
        for match in DEFINITION_RE.finditer(text):
            name = function_name(match.group(1))
            if name is not None:
                sites[name].append(source)
    return sites


def prototype_sites() -> dict[str, list[pathlib.Path]]:
    sites: dict[str, list[pathlib.Path]] = collections.defaultdict(list)
    for header_name in API_HEADERS:
        header = SOURCE_ROOT / header_name
        text = mask_comments(header.read_text(errors="surrogateescape"))
        names = {
            match.group(1)
            for expression in (MACRO_PROTOTYPE_RE, DIRECT_PROTOTYPE_RE)
            for match in expression.finditer(text)
            if match.group(1) != "QMAJIK_CALL_PARAMS"
        }
        for name in names:
            sites[name].append(header)
    return sites


def main() -> int:
    failures: list[str] = []
    definitions = definition_sites()
    prototypes = prototype_sites()

    missing = sorted(set(definitions) - set(prototypes))
    duplicate = sorted(
        name for name in definitions if len(prototypes.get(name, [])) != 1
    )
    orphaned = sorted(set(prototypes) - set(definitions))
    if missing:
        failures.append("definitions without API declarations: " +
                        ", ".join(missing))
    if duplicate:
        failures.append("game functions without one API owner: " +
                        ", ".join(duplicate))
    if orphaned:
        failures.append("API declarations without linked definitions: " +
                        ", ".join(orphaned))

    local_count = 0
    local_declarations: list[str] = []
    missing_include: list[str] = []
    for source in sorted(SOURCE_ROOT.glob("*.[cC]")):
        text = source.read_text(errors="surrogateescape")
        has_interface = source.resolve() in {
            path.resolve() for paths in definitions.values() for path in paths
        }
        for match in EXTERN_FUNCTION_RE.finditer(text):
            if function_name(match.group(1)) is None:
                continue
            local_count += 1
            has_interface = True
            line = text.count("\n", 0, match.start()) + 1
            local_declarations.append(f"{source.name}:{line}")
        if has_interface and '#include "qapi.h"' not in text:
            missing_include.append(source.name)

    if local_declarations:
        failures.append("C-local function declarations: " +
                        ", ".join(local_declarations))
    if missing_include:
        failures.append("function sources missing qapi.h: " +
                        ", ".join(sorted(missing_include)))

    missing_call_selectors = []
    for unit, header in UNIT_CALL_HEADERS.items():
        source = SOURCE_ROOT / f"{unit}.c"
        selector = f'#define QMAJIK_TURBO_CALL_HEADER "{header}"'
        if selector not in source.read_text(errors="surrogateescape"):
            missing_call_selectors.append(f"{source.name} -> {header}")
    if missing_call_selectors:
        failures.append("missing Turbo call-header selectors: " +
                        ", ".join(missing_call_selectors))

    long_headers = sorted(
        path.name for path in [SOURCE_ROOT / name for name in API_HEADERS] +
        [SOURCE_ROOT / name for name in UNIT_CALL_HEADERS.values()] +
        [SOURCE_ROOT / "apitypes.h", SOURCE_ROOT / "qapi.h",
         SOURCE_ROOT / "runapi.h", SOURCE_ROOT / "fileapi.h"]
        if len(path.stem) > 8 or len(path.suffix.lstrip(".")) > 3
    )
    if long_headers:
        failures.append("API headers outside DOS 8.3: " +
                        ", ".join(long_headers))

    print("function API audit")
    print(f"  game function names: {len(definitions)}")
    print(f"  canonical API owners: {len(set(definitions) & set(prototypes))}")
    print(f"  C-local function declaration sites: {local_count}")
    print(f"  generated Turbo call headers: {len(UNIT_CALL_HEADERS)}")
    print(f"  missing Turbo call-header selectors: {len(missing_call_selectors)}")
    print(f"  API headers outside DOS 8.3: {len(long_headers)}")

    if failures:
        for failure in failures:
            print("FAIL: " + failure, file=sys.stderr)
        return 1
    print("PASS: every game function has one API owner and no local prototypes")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
