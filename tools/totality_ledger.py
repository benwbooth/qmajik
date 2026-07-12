#!/usr/bin/env python3
"""The TOTALITY LEDGER (v1: strings): every user-visible string in
MAJIK.EXE must be CLAIMED by port source code — an unclaimed string is
un-transcribed behavior by definition (the wear command's 'remove the
one you are wearing first!', the OSD's 'DunLev', the name builder's
"cursed'" all sat unclaimed while the dashboard read 100%).

Method: scan the load image for printable ASCII runs (>= 4 chars,
NUL-terminated, in the data segments), normalize, and search the port
source tree for each. Report unclaimed strings grouped by data segment
so transcription work can be ordered.

Run: python3 tools/totality_ledger.py [--all]   (default: unclaimed only)
"""
import os
import re
import string
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IMG = os.path.join(ROOT, "analysis/disasm/majik/raw/majik_load.bin")

PRINTABLE = set(string.printable.encode()) - set(b"\t\n\r\x0b\x0c")


def extract_strings(img, min_len=4):
    """NUL-terminated printable runs. Returns [(offset, text)]."""
    out = []
    run = bytearray()
    start = None
    for i, b in enumerate(img):
        if b in PRINTABLE:
            if start is None:
                start = i
            run.append(b)
        else:
            if b == 0 and len(run) >= min_len:
                out.append((start, run.decode("ascii", "replace")))
            run.clear()
            start = None
    return out


def looks_user_visible(s):
    # Filter tool noise: needs a lowercase letter or a known UI shape,
    # and mostly word characters.
    if not re.search(r"[a-z]", s) and not re.search(r"[A-Z]{2,}:", s):
        return False
    wordish = sum(1 for c in s if c.isalnum() or c in " '!?.,:;()%-<>/")
    return wordish >= len(s) * 0.85


def main():
    img = open(IMG, "rb").read()
    strings = [(o, s) for o, s in extract_strings(img) if looks_user_visible(s)]

    src = []
    for base, _dirs, files in os.walk(os.path.join(ROOT, "src")):
        for f in files:
            if f.endswith(".rs"):
                src.append(open(os.path.join(base, f), encoding="utf-8").read())
    corpus = "\n".join(src)

    # The Borland C / BGI runtime's own diagnostics (segment 0x3fe0..0x4050
    # region: 'Turbo-C - Copyright', 'Graphics error', DOS error names) are
    # the compiler runtime, not game behavior — the only exempt block.
    def exempt(off):
        return 0x3FE00 <= off < 0x40560

    show_all = "--all" in sys.argv
    claimed = unclaimed = exempted = 0
    rows = []
    for off, s in strings:
        if exempt(off):
            exempted += 1
            continue
        # A string is claimed when its meaningful text appears in the port
        # (whitespace-normalized, case-sensitive).
        needle = s.strip()
        ok = len(needle) >= 4 and needle in corpus
        if ok:
            claimed += 1
        else:
            unclaimed += 1
            rows.append((off, s))
        if show_all:
            print(f"{'OK ' if ok else 'RED'} {off:#07x} {s!r}")

    if not show_all:
        for off, s in rows:
            print(f"RED {off:#07x} {s!r}")
    total = claimed + unclaimed
    print(f"\nTOTALITY (strings): {claimed}/{total} claimed "
          f"({100 * claimed // max(1, total)}%) — {unclaimed} RED "
          f"({exempted} Borland-runtime exempt)")


if __name__ == "__main__":
    main()
