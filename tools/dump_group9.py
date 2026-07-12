#!/usr/bin/env python3
"""Dump item groups 0 and 9 (doors/stairs/fixtures + death remains):
stride-11 records with glyph/value + their stride-33 variant rows' names,
category word, and chain/material presence — the ITEM_GROUPS/
ITEM_DESCRIPTOR_NAMES extension source."""
import struct, pathlib
data = (pathlib.Path(__file__).resolve().parent.parent /
        "analysis/disasm/majik/raw/majik_load.bin").read_bytes()

def far(off):
    o, s = struct.unpack_from("<HH", data, off)
    return s * 16 + o

def cstr(fl, n=48):
    out = bytearray()
    while data[fl] and len(out) < n:
        out.append(data[fl]); fl += 1
    return out.decode("ascii", "replace")

T1 = 0x40AE0 + 0x4187
for g in (0, 9):
    tbl = far(T1 + g * 4)
    # record count: walk stride-11 until the +5 T2 ptr is null/invalid
    print(f"== group {g} table {tbl:#x}")
    for r in range(16):
        rec = tbl + r * 0x0B
        glyph = data[rec]
        t2 = far(rec + 5)
        count = struct.unpack_from("<H", data, rec + 9)[0]
        if t2 == 0 or t2 > len(data) or count == 0 or count > 40:
            print(f"  r{r}: END (glyph={glyph:#x} t2={t2:#x} count={count})")
            break
        print(f"  r{r}: glyph={glyph:#x} ({chr(glyph) if 32<=glyph<127 else '?'}) count={count} t2={t2:#x}")
        for v in range(count):
            row = t2 + v * 0x21
            nm = far(row)
            name = cstr(nm) if 0 < nm < len(data) else "?"
            cat = struct.unpack_from("<H", data, row + 0x1D)[0]
            chain = far(row + 0x15)
            mat = struct.unpack_from("<H", data, chain and 0x40AE0 + ((struct.unpack_from('<H', data, chain)[0] << 4) & 0xFFFF) + 0xA or 0)[0] if chain else None
            print(f"    v{v}: {name!r} cat={cat:#06x} chain={chain:#x}")
