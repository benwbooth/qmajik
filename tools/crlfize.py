#!/usr/bin/env python3
"""Normalize line endings to CRLF for Turbo C 2.01 sources.

TCC silently truncates its input at the first LF-only line, so every
file under recomp/source must be strictly CRLF. Run after any edit:

    python3 tools/crlfize.py recomp/source/gameinit.c ...
    python3 tools/crlfize.py --all          # every recomp/source/*.c
    python3 tools/crlfize.py --check --all  # report offenders, change nothing
"""
import sys
from pathlib import Path


def normalize(path, check):
    data = path.read_bytes()
    fixed = data.replace(b"\r\n", b"\n").replace(b"\r", b"\n")
    fixed = fixed.replace(b"\n", b"\r\n")
    if fixed == data:
        return False
    if check:
        print(f"LF-only lines: {path}")
    else:
        path.write_bytes(fixed)
        print(f"normalized: {path}")
    return True


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    check = "--check" in sys.argv
    if "--all" in sys.argv:
        root = Path(__file__).resolve().parent.parent / "recomp" / "source"
        paths = sorted(root.glob("*.[cChH]"))
    else:
        paths = [Path(a) for a in args]
    dirty = sum(normalize(p, check) for p in paths)
    if check and dirty:
        sys.exit(1)


if __name__ == "__main__":
    main()
