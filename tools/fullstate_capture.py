#!/usr/bin/env python3
"""Full-state per-turn capture (axis E): serialize the booted original's
ENTIRE record graph after each key — every walk-list actor (fields +
both child chains) and every object-registry item (fields + the +0x14
chain) — so the differ compares state wholesale, not projections.

Usage: <unicorn python> tools/fullstate_capture.py <snapshot> <out.json> [keys...]
"""
import json
import sys
sys.path.insert(0, 'tools')
from emu_boot import load_snapshot

SNAP, OUT = sys.argv[1], sys.argv[2]
KEYS = sys.argv[3:]
g = load_snapshot(SNAP)
DS = 0x40570


def chain(node_flat, limit=64):
    out = []
    node = node_flat
    hops = 0
    while 0 < node < 0x100000 - 0x20 and hops < limit:
        hops += 1
        out.append({
            "kind": g.r16(node + 0x8),
            "cb": g.r16(node + 0xA),
            "flags": g.r16(node + 0xC),
            "code": g.r16(node + 0xE),
            "param": g.r16(node + 0x10),
            "mag": g.r16(node + 0x12),
        })
        node = g.r16(node) + g.r16(node + 2) * 16
    return out


def far(flat):
    return g.r16(flat) + g.r16(flat + 2) * 16


def snapshot_state():
    player = far(DS + 0x143)
    actors = []
    node = far(DS + 0x13F)
    seen = set()
    while 0 < node < 0x100000 - 0x40 and node not in seen and len(seen) < 512:
        seen.add(node)
        actors.append({
            "player": node == player,
            "x": g.r8(node + 0x2B),
            "y": g.r8(node + 0x2C),
            "dmg": g.r16(node + 0x10),
            "due": g.r16(node + 0x24),
            "type": g.r8(node + 0x26),
            "glyph": g.r8(node + 0x2E),
            "f2d": g.r8(node + 0x2D),
            "f30": g.r8(node + 0x30),
            "props": chain(far(node + 0x08)),
            "sched": chain(far(node + 0x14)),
        })
        node = far(node)
    # object registry: [40ac:0xa] table, slot -> item record
    tab = far(0x40AC0 + 0xA)
    items = []
    for slot in range(1, 256):
        rec = far(tab + slot * 4)
        if rec == 0:
            continue
        items.append({
            "slot": slot,
            "cond": g.r8(rec + 0xA),
            "state": g.r8(rec + 0xB),
            "qty": g.r8(rec + 0xC),
            "kind": g.r8(rec + 0xD),
            "variant": g.r8(rec + 0xE),
            "desc": g.r8(rec + 0xF),
            "flags": g.r16(rec + 0x10),
            "children": chain(far(rec + 0x14)),
        })
    return {"rng": g.r16(0x53402) << 16 | g.r16(0x53400),
            "actors": actors, "items": items}


turns = [snapshot_state()]
for key in KEYS:
    g.keys = [key]
    g.run(400_000_000)
    turns.append(snapshot_state())

json.dump(turns, open(OUT, "w"))
t0 = turns[0]
print(f"captured {len(turns)} turns: {len(t0['actors'])} actors, "
      f"{len(t0['items'])} items, "
      f"{sum(len(a['props']) + len(a['sched']) for a in t0['actors'])} actor children, "
      f"{sum(len(i['children']) for i in t0['items'])} item children")
