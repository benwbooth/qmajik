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


def table_served_offsets(img):
    """Strings the PORT'S TABLE READERS serve at runtime from the embedded
    original tables (analysis/oracle/descriptor_tables.bin) — behaviorally
    claimed (the 98-name differ verified their composition byte-exactly),
    invisible to the source grep. Replicates the port's readers:
    effect_table_name (stride-33 at 0x4CA50), the item descriptor tables
    (40ae:4187), and the monster family/variant/form names (0x45D50)."""
    import struct

    def far(off):
        if off + 4 > len(img):
            return 0
        o, sg = struct.unpack_from("<HH", img, off)
        return sg * 16 + o

    served = set()

    def claim(flat):
        if 0 < flat < len(img) and img[flat]:
            served.add(flat)

    # 1. The stride-33 status/effect-name table at 0x4CA50 (name offset
    #    word at entry+5, string in the same segment) — effect_table_name.
    base = 0x4CA50
    for entry in range(0x200):
        pos = base + entry * 33 + 5
        if pos + 2 > len(img):
            break
        off = struct.unpack_from("<H", img, pos)[0]
        if 0 < off < 0x8000:
            claim(base + off)

    # 2. The ten item groups (T1 = 40ae:4187): stride-11 records ->
    #    +5 variant tables -> stride-33 rows -> +0 far name pointers —
    #    item_descriptor_name / the name builder.
    t1 = 0x40AE0 + 0x4187
    for g in range(10):
        tbl = far(t1 + g * 4)
        if not (0x40000 < tbl < len(img)):
            continue
        for r in range(16):
            rec = tbl + r * 0x0B
            t2 = far(rec + 5)
            count = struct.unpack_from("<H", img, rec + 9)[0] if rec + 11 <= len(img) else 0
            if not (0x40000 < t2 < len(img)) or not (0 < count <= 40):
                break
            for v in range(count):
                claim(far(t2 + v * 0x21))

    # 3. Monster family table (0x45D50+0x3144, 12-byte rows) -> variant
    #    rows (stride 0x32) name ptrs + the 5-byte form rows' far names.
    fam = 0x45D50 + 0x3144
    for k in range(64):
        row = fam + k * 12
        vtbl = far(row)
        if not (0x40000 < vtbl < len(img)):
            continue
        for v in range(20):
            vrow = vtbl + v * 0x32
            nm = far(vrow)
            if not (0x40000 < nm < len(img)):
                break
            claim(nm)
            forms = far(vrow + 4)
            if 0x40000 < forms < len(img):
                for f in range(8):
                    claim(far(forms + f * 5))

    return served


def main():
    img = open(IMG, "rb").read()
    strings = [(o, s) for o, s in extract_strings(img) if looks_user_visible(s)]
    served = table_served_offsets(img)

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
        ok = (len(needle) >= 4 and needle in corpus) or off in served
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
