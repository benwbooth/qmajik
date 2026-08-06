#!/usr/bin/env python3
"""Audit direct recovered calls against their implementation arities."""

from __future__ import annotations

import collections
import json
import pathlib
import subprocess
import sys

import generate_function_api


ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE_ROOT = ROOT / "recomp" / "source"

CLANG_ARGUMENTS = [
    "clang", "-Qunused-arguments", "-x", "c", "-fsyntax-only",
    "-ferror-limit=0", "-std=c89", "-Wno-unknown-pragmas",
    "-Wno-format-security", "-Wno-int-conversion",
    "-Wno-incompatible-library-redeclaration",
    "-Wno-deprecated-non-prototype",
    "-Dfar=", "-Dnear=", "-Dhuge=", "-Dinterrupt=", "-Dpascal=",
    "-Dcdecl=", "-D__HUGE__=1", "-D__TURBOC__=0x0201",
    f"-I{SOURCE_ROOT}", f"-I{ROOT / 'recomp' / 'candidates'}",
    f"-I{ROOT / 'recomp' / 'toolchains' / 'tc201' / 'TC' / 'INCLUDE'}",
    "-Xclang", "-ast-dump=json",
]

# This is an observed property of the original executable, not a declaration
# workaround.  The fightall caller pushes one far pointer; the poolmem callee
# reads a second one from the adjacent caller frame.  Supplying the obvious
# list-head argument changes the exact binary, so keep this exception visible
# until the recovered implementation can model it semantically and exactly.
EXACT_ABI_EXCEPTIONS = {
    ("recomp/source/fightall.c", "take_holder_of_record", 1):
        "original fightall call omits the callee's second far pointer",
    ("recomp/source/typeall.c", "has_two_open_directions", 2):
        "original dirpath call omits direction; the callee reads the adjacent caller stack word",
}


def definition_arities():
    fixed = collections.defaultdict(set)
    variadic = collections.defaultdict(set)
    for name, entries in generate_function_api.parse_definitions().items():
        for entry in entries:
            start = entry.signature.find("(", entry.signature.find(name))
            end = entry.signature.rfind(")")
            parameters = entry.signature[start + 1:end].strip()
            if not parameters or parameters == "void":
                fixed[name].add(0)
                continue
            pieces = [piece.strip() for piece in parameters.split(",")]
            if pieces[-1] == "...":
                variadic[name].add(len(pieces) - 1)
            else:
                fixed[name].add(len(pieces))
    return fixed, variadic


def referenced_function(node):
    if not isinstance(node, dict):
        return None
    referenced = node.get("referencedDecl", {})
    if referenced.get("kind") == "FunctionDecl":
        return referenced.get("name")
    for child in node.get("inner", []):
        name = referenced_function(child)
        if name is not None:
            return name
    return None


def call_location(node, default_source):
    begin = node.get("range", {}).get("begin", {})
    # Each physical fragment is checked on its own.  Ignore copies reached
    # through a composite source's #include chain so one call has one owner.
    if "includedFrom" in begin:
        return None
    location = begin.get("spellingLoc", begin)
    if "includedFrom" in location:
        return None
    file_name = location.get("file")
    if file_name is None:
        file_name = str(default_source)
    path = pathlib.Path(file_name)
    try:
        relative = path.resolve().relative_to(ROOT)
    except ValueError:
        relative = path
    line = location.get("line", 0)
    column = location.get("col", 0)
    if line == 0 and "offset" in location and path.resolve() == default_source.resolve():
        text = default_source.read_text(errors="surrogateescape")
        offset = location["offset"]
        line = text.count("\n", 0, offset) + 1
        column = offset - text.rfind("\n", 0, offset)
    if line == 0:
        return None
    return str(relative), line, column


def iter_calls(node):
    if not isinstance(node, dict):
        return
    if node.get("kind") == "CallExpr":
        yield node
    for child in node.get("inner", []):
        yield from iter_calls(child)


def arity_matches(name, count, fixed, variadic):
    if count in fixed.get(name, set()):
        return True
    return any(count >= minimum for minimum in variadic.get(name, set()))


def main():
    fixed, variadic = definition_arities()
    game_functions = set(fixed) | set(variadic)
    calls = set()
    failed_sources = []

    for source in sorted(SOURCE_ROOT.glob("*.[cC]")):
        result = subprocess.run(
            CLANG_ARGUMENTS + [str(source)],
            cwd=ROOT,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            check=False,
        )
        if result.returncode != 0:
            failed_sources.append(source.name)
            continue
        tree = json.loads(result.stdout)
        for call in iter_calls(tree):
            children = call.get("inner", [])
            if not children:
                continue
            name = referenced_function(children[0])
            if name not in game_functions:
                continue
            location = call_location(call, source)
            if location is None:
                continue
            calls.add((*location, name, len(children) - 1))

    mismatches = sorted(
        call for call in calls
        if not arity_matches(call[3], call[4], fixed, variadic)
    )
    exceptions = []
    unexpected = []
    for call in mismatches:
        key = (call[0], call[3], call[4])
        if key in EXACT_ABI_EXCEPTIONS:
            exceptions.append(call)
        else:
            unexpected.append(call)
    observed_exception_keys = {
        (call[0], call[3], call[4]) for call in exceptions
    }
    stale_exceptions = set(EXACT_ABI_EXCEPTIONS) - observed_exception_keys

    mismatched_names = {call[3] for call in unexpected}
    observed = collections.defaultdict(collections.Counter)
    for _file, _line, _column, name, count in calls:
        if name in mismatched_names:
            observed[name][count] += 1

    print("call-arity audit")
    print(f"  recovered direct call sites: {len(calls)}")
    print(f"  source files rejected by Clang: {len(failed_sources)}")
    print(f"  unexpected call/definition arity mismatches: {len(unexpected)}")
    print(f"  documented exact-ABI exceptions: {len(exceptions)}")
    print(f"  functions with mismatched calls: {len(mismatched_names)}")
    for name in sorted(mismatched_names):
        expected = "/".join(map(str, sorted(fixed.get(name, set()))))
        counts = ", ".join(
            f"{arity} args x {sites}"
            for arity, sites in sorted(observed[name].items())
        )
        print(f"    {name}: definition {expected}; calls {counts}")
    for file_name, line, column, name, count in unexpected:
        expected = sorted(fixed.get(name, set()))
        variadic_minimums = sorted(variadic.get(name, set()))
        expectation = "/".join(map(str, expected))
        if variadic_minimums:
            suffix = "/".join(f"{value}+" for value in variadic_minimums)
            expectation = "/".join(filter(None, [expectation, suffix]))
        print(
            f"FAIL: {file_name}:{line}:{column}: {name} has {count} "
            f"arguments; definition expects {expectation}",
            file=sys.stderr,
        )
    for file_name, line, column, name, count in exceptions:
        reason = EXACT_ABI_EXCEPTIONS[(file_name, name, count)]
        print(
            f"NOTE: {file_name}:{line}:{column}: {name}: {reason}"
        )
    for file_name, name, count in sorted(stale_exceptions):
        print(
            f"FAIL: stale exact-ABI exception: {file_name}: {name} "
            f"with {count} arguments",
            file=sys.stderr,
        )
    if failed_sources:
        print(
            "FAIL: Clang rejected sources: " + ", ".join(failed_sources),
            file=sys.stderr,
        )
    if unexpected or stale_exceptions or failed_sources:
        return 1
    print("PASS: direct calls agree with recovered definition arities, except "
          "for documented exact-ABI behavior")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
