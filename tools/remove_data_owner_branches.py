#!/usr/bin/env python3
"""Remove recovered standalone-data forks after canonical ownership exists."""

from pathlib import Path
import re
import sys


SOURCE_ROOT = Path(__file__).resolve().parents[1] / "recomp" / "source"
DIRECTIVE = re.compile(r"^\s*#\s*(ifdef|ifndef)\s+([A-Za-z_]\w*)\s*$")
CONTROL = re.compile(r"^\s*#\s*(if|ifdef|ifndef|else|elif|endif)\b")


def matching_branch(lines, start):
    depth = 0
    alternate = None
    for index in range(start + 1, len(lines)):
        match = CONTROL.match(lines[index])
        if not match:
            continue
        directive = match.group(1)
        if directive in ("if", "ifdef", "ifndef"):
            depth += 1
        elif directive == "endif":
            if depth == 0:
                return alternate, index
            depth -= 1
        elif directive in ("else", "elif") and depth == 0:
            if alternate is not None:
                raise ValueError("multiple top-level alternatives are unsupported")
            alternate = index
    raise ValueError("unterminated preprocessor conditional")


def select_owner_branches(lines, symbol):
    output = []
    index = 0
    while index < len(lines):
        match = DIRECTIVE.match(lines[index])
        if not match or match.group(2) != symbol:
            output.append(lines[index])
            index += 1
            continue
        alternate, end = matching_branch(lines, index)
        first_end = alternate if alternate is not None else end
        first = lines[index + 1:first_end]
        second = lines[alternate + 1:end] if alternate is not None else []
        selected = first if match.group(1) == "ifdef" else second
        output.extend(select_owner_branches(selected, symbol))
        index = end + 1
    return output


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: remove_data_owner_branches.py SYMBOL")
    symbol = sys.argv[1]
    changed = []
    for path in sorted(SOURCE_ROOT.glob("*.[cChH]")):
        original = path.read_text()
        lines = original.splitlines(keepends=True)
        rewritten = "".join(select_owner_branches(lines, symbol))
        if rewritten != original:
            path.write_text(rewritten)
            changed.append(path.name)
    print(f"{symbol}: rewrote {len(changed)} files")
    for name in changed:
        print(name)


if __name__ == "__main__":
    main()
