#!/usr/bin/env python3
"""Replace temporary object-like macro aliases with their C expressions.

The recovered translation units originally used local ``#define``/``#undef``
pairs to avoid name collisions while fragments were being assembled.  Once a
translation unit has stable contextual names, retaining those aliases only
hides the declarations and field accesses from readers and language servers.

This tool handles the deliberately narrow, mechanically safe case: a
lower-case object-like definition whose scope ends at a matching ``#undef``, a
redefinition, or the end of the file.  It expands whole identifier tokens in
the owning source file and removes the alias directives.  Header includes are
not macro-expanded by this tool; the exact Turbo C rebuild remains the oracle
for the rare historical include that intentionally observed an alias.

Function-like, commented, and preprocessor-observed macros are left for manual
refactoring.
"""

from __future__ import annotations

import argparse
import re
from pathlib import Path


DEFINE = re.compile(
    r"(?m)^[ \t]*#[ \t]*define[ \t]+"
    r"(?P<name>[a-z][a-z0-9_]*)[ \t]+"
    r"(?P<value>[^\r\n]*?)[ \t]*(?P<newline>\r?\n)"
)


def logical_definition(text: str, definition: re.Match[str]) -> tuple[str, int]:
    """Return a joined object-like replacement and its physical end."""

    parts = []
    value = definition.group("value").rstrip()
    end = definition.end()
    while value.endswith("\\"):
        parts.append(value[:-1].rstrip())
        following = re.match(r"[^\r\n]*(?:\r?\n|$)", text[end:])
        if following is None:
            break
        value = following.group(0).rstrip("\r\n").strip()
        end += following.end()
    parts.append(value)
    return " ".join(part for part in parts if part), end


def expand_file(path: Path) -> int:
    text = path.read_text(encoding="utf-8")
    expansion_count = 0
    search_from = 0

    while True:
        definition = DEFINE.search(text, search_from)
        if definition is None:
            break

        name = definition.group("name")
        value, definition_end = logical_definition(text, definition)
        if "/*" in value or "//" in value or "#" in value:
            search_from = definition_end
            continue

        undef_pattern = re.compile(
            rf"(?m)^[ \t]*#[ \t]*undef[ \t]+{re.escape(name)}"
            rf"[ \t]*(?P<newline>\r?\n)"
        )
        redefine_pattern = re.compile(
            rf"(?m)^[ \t]*#[ \t]*define[ \t]+{re.escape(name)}\b"
        )
        undefinition = undef_pattern.search(text, definition_end)
        redefinition = redefine_pattern.search(text, definition_end)
        if redefinition is not None and (
            undefinition is None or redefinition.start() < undefinition.start()
        ):
            search_from = definition_end
            continue

        scope_end = undefinition.start() if undefinition is not None else len(text)
        tail_start = undefinition.end() if undefinition is not None else scope_end

        body = text[definition_end:scope_end]
        if re.search(
            rf"(?m)^[ \t]*#[^\r\n]*\b{re.escape(name)}\b", body
        ):
            search_from = definition_end
            continue

        expanded_body, replacements = re.subn(
            rf"(?<![A-Za-z0-9_.]){re.escape(name)}(?![A-Za-z0-9_])",
            value,
            body,
        )
        text = (
            text[: definition.start()]
            + expanded_body
            + text[tail_start:]
        )
        expansion_count += 1
        search_from = definition.start()

    if expansion_count:
        path.write_text(text, encoding="utf-8", newline="")
    return expansion_count


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("paths", nargs="+", type=Path)
    args = parser.parse_args()

    total = 0
    for path in args.paths:
        count = expand_file(path)
        total += count
        print(f"{path}: expanded {count} scoped aliases")
    print(f"expanded {total} scoped aliases")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
