#!/usr/bin/env python3
"""Dump the effect-callback dispatch table (base 0x4e121): selector -> original
function flat address. Every cb-family effect (frost, fire, poison, buffs, …) is
dispatched through this table, so this maps each `cbN` in the port to the exact
original function to differential-verify against.

Validated: cb45 -> 0x2c2f2 (frost tick), cb140 -> 0x22d53 (fear), cb141 ->
0x22353, cb171 -> 0x224f0 — all match the port's cb-family.

Writes docs/cb-table.csv.
"""
import os
import struct

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = os.path.join(ROOT, "analysis/disasm/majik/raw/majik_load.bin")
OUT = os.path.join(ROOT, "docs/cb-table.csv")
BASE = 0x4E121
N_SLOTS = 177


def main():
    data = open(BIN, "rb").read()
    rows = []
    for slot in range(N_SLOTS):
        a = BASE + slot * 4
        off, seg = struct.unpack("<HH", data[a : a + 4])
        flat = seg * 16 + off
        rows.append((slot, seg, off, flat))
    with open(OUT, "w") as fh:
        fh.write("selector,seg_off,flat\n")
        for slot, seg, off, flat in rows:
            fh.write(f"{slot},{seg:04x}:{off:04x},0x{flat:05x}\n")
    # Distinct target functions (some selectors share a handler).
    distinct = sorted(set(r[3] for r in rows if r[3] > 0x1000))
    print(f"effect-callback table @ 0x{BASE:05x}: {N_SLOTS} slots, "
          f"{len(distinct)} distinct handler functions")
    print(f"wrote {OUT}")


if __name__ == "__main__":
    raise SystemExit(main())
