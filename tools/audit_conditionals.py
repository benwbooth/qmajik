#!/usr/bin/env python3
"""Reject unreviewed conditional-compilation branches in recovered sources.

The authoritative build has one configuration.  The only non-guard branches
that remain are historical fragment selectors and centralized host-analysis
ABI adapters; data ownership and fallback implementations must be direct.
"""

from __future__ import annotations

import pathlib
import re
import sys


ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE = ROOT / "recomp" / "source"
SUFFIXES = {".c", ".C", ".h", ".H"}
OPENING = re.compile(r"^\s*#\s*(if|ifdef|ifndef|elif)\b(.*)$")
DEFINE = re.compile(r"^\s*#\s*define\s+([A-Za-z_]\w*)\b")
HEADER_GUARD = re.compile(r"^\s*#\s*ifndef\s+([A-Za-z_]\w*)\s*$")

RETIRED_MARKERS = (
    "QMAJIK_OMIT_",
    "QMAJIK_PARTYALL_HEAD_ONLY",
    "QMAJIK_PARTYALL_TAIL_ONLY",
    "QMAJIK_TYPEDATA_",
    "QMAJIK_NATIVE_DATA_",
    "QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT",
    "_DATA_OWNER",
    "_TRANSLATION_UNIT",
    "_EXTERN_ONLY",
    "_TYPE_DEFINED",
    "_LAYOUT_DECLARED",
)


def source_files() -> list[pathlib.Path]:
    return sorted(
        path for path in SOURCE.iterdir()
        if path.is_file() and path.suffix in SUFFIXES
    )


def header_guard_line(lines: list[str]) -> int | None:
    """Return the one-based opening line of a conventional header guard."""
    for index, line in enumerate(lines):
        match = HEADER_GUARD.match(line)
        if match is None:
            if OPENING.match(line) is not None:
                return None
            continue
        guard = match.group(1)
        for following in lines[index + 1:]:
            define = DEFINE.match(following)
            if define is not None:
                return index + 1 if define.group(1) == guard else None
            if OPENING.match(following) is not None:
                return None
        return None
    return None


def main() -> int:
    counts = {"header guards": 0, "fragment selectors": 0,
              "compiler ABI adapters": 0}
    errors: list[str] = []
    retired: list[str] = []

    for path in source_files():
        text = path.read_text(errors="replace")
        lines = text.splitlines()
        guard_line = header_guard_line(lines) if path.suffix.lower() == ".h" else None

        for marker in RETIRED_MARKERS:
            for number, line in enumerate(lines, 1):
                if marker in line:
                    retired.append(f"{path.name}:{number}:{marker}")

        for number, line in enumerate(lines, 1):
            match = OPENING.match(line)
            if match is None:
                continue
            directive, expression = match.groups()
            expression = expression.strip()
            if directive == "elif":
                # An elif belongs to the same reviewed family as its expression.
                pass
            elif guard_line == number:
                counts["header guards"] += 1
                continue

            if "QMAJIK_PART" in expression or "QMAJIK_SEGMENT" in expression:
                if path.suffix.lower() != ".c":
                    errors.append(
                        f"{path.name}:{number}: fragment selector outside a C fragment"
                    )
                counts["fragment selectors"] += 1
                continue

            if any(name in expression for name in (
                "__clang__", "QMAJIK_TURBO_CALL_HEADER",
                "QMAJIK_FAR_STRING_IMPLEMENTATION", "QMAJIK_MODERN",
            )):
                if path.suffix.lower() != ".h":
                    errors.append(
                        f"{path.name}:{number}: compiler ABI branch outside a header"
                    )
                counts["compiler ABI adapters"] += 1
                continue

            errors.append(
                f"{path.name}:{number}: unreviewed #{directive} {expression}"
            )

    if retired:
        errors.extend("retired conditional marker: " + site for site in retired)

    print("conditional-compilation audit")
    for label, count in counts.items():
        print(f"  {label}: {count}")
    print(f"  retired conditional markers: {len(retired)}")
    print(f"  unreviewed conditional branches: {len(errors) - len(retired)}")

    if errors:
        for error in errors:
            print("FAIL: " + error, file=sys.stderr)
        return 1
    print("PASS: every conditional is a guard, fragment selector, or ABI adapter")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
