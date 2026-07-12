#!/usr/bin/env python3
"""Name-builder oracle (task: transcribe 0xd5f5 at totality): in the
booted original, call the item name/description builder `0d01:05e5` on
every pack, loadout, and map-registry item, and record the COMPOSED
STRING next to the item's raw fields + child-effect chain. The Rust
port's display_name must reproduce every string byte-for-byte.

Usage: <unicorn python> tools/scenario_names.py <snapshot> <out.json>
"""
import json
import sys

sys.path.insert(0, 'tools')
from emu_boot import load_snapshot

DS = 0x40570
g = load_snapshot(sys.argv[1])


def far(flat):
    return g.r16(flat) + g.r16(flat + 2) * 16


def cstr(flat, n=96):
    out = bytearray()
    for i in range(n):
        c = g.r8(flat + i)
        if c == 0:
            break
        out.append(c)
    return out.decode('ascii', 'replace')


def chain(node, limit=64):
    out = []
    hops = 0
    while 0 < node < 0x100000 - 0x20 and hops < limit:
        hops += 1
        kind, cb, code = g.r16(node + 8), g.r16(node + 0xA), g.r16(node + 0xE)
        if cb > 0x200 or code > 0x1000:
            break
        out.append({"kind": kind, "cb": cb, "flags": g.r16(node + 0xC),
                    "code": code, "param": g.r16(node + 0x10),
                    "mag": g.r16(node + 0x12)})
        node = far(node)
    return out


def item_row(rec, where):
    ax, dx = g.call_far(0xD5F5, [rec & 0xF, rec >> 4], cs=0x0D01)
    return {
        "where": where,
        "name": cstr(dx * 16 + ax),
        "raw": g.rbytes(rec, 0x20).hex(),
        "cond": g.r8(rec + 0xA), "state": g.r8(rec + 0xB),
        "qty": g.r8(rec + 0xC), "kind": g.r8(rec + 0xD),
        "variant": g.r8(rec + 0xE), "desc": g.r8(rec + 0xF),
        "flags": g.r16(rec + 0x10),
        "children": chain(far(rec + 0x14)),
    }


rows = []
player = far(DS + 0x143)
for label, off in (("pack", 0x18), ("loadout", 0x1C)):
    node = far(player + off)
    hops = 0
    while 0 < node < 0x100000 - 0x20 and hops < 24:
        hops += 1
        rows.append(item_row(node, label))
        node = far(node)

tab = far(0x40AC0 + 0xA)
grid = far(DS + 0x108)
slots = set()
for x in range(100):
    for y in range(50):
        s = g.r16(grid + x * 0x190 + y * 8)
        if s:
            slots.add(s)
for slot in sorted(slots):
    # Walk the FULL sibling chain (next ptr at +0x0) — cells CHAIN records
    # (the 0af5:1e4d attach head-inserts); the first fixture capture only
    # took chain heads and undercounted stacks/chained wares.
    rec = far(tab + slot * 4)
    hops = 0
    while 0 < rec < 0x100000 - 0x20 and hops < 24:
        hops += 1
        rows.append(item_row(rec, f"slot{slot}"))
        rec = far(rec)

json.dump(rows, open(sys.argv[2], "w"), indent=1)
print(f"{len(rows)} item names captured")
