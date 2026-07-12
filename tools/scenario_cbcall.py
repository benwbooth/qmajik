#!/usr/bin/env python3
"""In-state callback scenario harness (axis F3): execute a dark
dispatch-table handler in the BOOTED original — a freshly allocated
child (via the game's own allocator 21b3:00f9) linked onto a real
actor's chain, then `handler(source, child)` through the table entry —
and record the observable contract: return AX, RNG dword before/after,
the actor record delta, both child chains after, and (under
QMAJIK_COVERAGE) the executed blocks that light up the dark region.

Usage: <unicorn python> tools/scenario_cbcall.py <snapshot> <sel> \
           kind=K,code=C,param=P,mag=M,flags=F \
           [actor=N|player] [link=props|sched|none] [extra=word,...]
Output: one JSON object on stdout.
"""
import json
import struct
import sys

sys.path.insert(0, 'tools')
from emu_boot import load_snapshot

DS = 0x40570
ALLOC_CHILD = 0x21C29          # 21b3:00f9 alloc(kind,param,mag,code,cb)
DISPATCH_TABLE = 0x4E121       # [4ca5:0x16d1] stride-4 far ptrs

snap, sel = sys.argv[1], int(sys.argv[2], 0)
spec = dict(kv.split('=') for kv in sys.argv[3].split(','))
kind = int(spec.get('kind', '0'), 0)
code = int(spec.get('code', '0'), 0)
param = int(spec.get('param', '0'), 0)
mag = int(spec.get('mag', '0'), 0)
flags = int(spec.get('flags', '0'), 0)
opts = dict(a.split('=') for a in sys.argv[4:] if '=' in a)
actor_pick = opts.get('actor', 'player')
link_mode = opts.get('link', 'props')
extra = [int(w, 0) for w in opts.get('extra', '').split(',') if w]

g = load_snapshot(snap)


def far(flat):
    return g.r16(flat) + g.r16(flat + 2) * 16


def chain(node, limit=64):
    out = []
    hops = 0
    while 0 < node < 0x100000 - 0x20 and hops < limit:
        hops += 1
        k, cb, c = g.r16(node + 8), g.r16(node + 0xA), g.r16(node + 0xE)
        if cb > 0x200 or c > 0x1000:
            break
        if k or cb or c:
            out.append([k, cb, g.r16(node + 0xC), c,
                        g.r16(node + 0x10), g.r16(node + 0x12)])
        node = far(node)
    return out


def actor_fields(node):
    return {
        "x": g.r8(node + 0x2B), "y": g.r8(node + 0x2C),
        "dmg": g.r16(node + 0x10), "due": g.r16(node + 0x24),
        "type": g.r8(node + 0x26), "glyph": g.r8(node + 0x2E),
        "f2d": g.r8(node + 0x2D), "f2f": g.r8(node + 0x2F),
        "f30": g.r8(node + 0x30), "save": g.r8(node + 0x28),
        "potency": g.r8(node + 0x2A),
    }


# -- pick the source actor
if actor_pick == 'player':
    actor = far(DS + 0x143)
else:
    node = far(DS + 0x13F)
    for _ in range(int(actor_pick)):
        node = far(node)
    actor = node

# -- allocate the child with the game's own allocator, then fill flags
ax, dx = g.call_far(ALLOC_CHILD, [kind, param, mag, code, sel])
child = dx * 16 + ax
assert 0 < child < 0x100000, hex(child)
g.w16(child + 0xC, flags)

# -- link it (head-insert) so unlink/removal paths behave faithfully
head_off = {'props': 0x08, 'sched': 0x14}.get(link_mode)
if head_off is not None:
    g.w16(child + 0, g.r16(actor + head_off))
    g.w16(child + 2, g.r16(actor + head_off + 2))
    g.w16(actor + head_off, ax)
    g.w16(actor + head_off + 2, dx)

before = actor_fields(actor)
rng_before = g.r16(0x53402) << 16 | g.r16(0x53400)

# -- the dispatch: handler(source_pair, child_pair [, extra...])
entry = far(DISPATCH_TABLE + sel * 4)
args = [actor & 0xF, actor >> 4, ax, dx] + extra
ret_ax, ret_dx = g.call_far(entry, args)

after = actor_fields(actor)
delta = {k: [before[k], after[k]] for k in before if before[k] != after[k]}
print(json.dumps({
    "sel": sel, "entry": f"0x{entry:05x}",
    "child": [kind, sel, flags, code, param, mag],
    "ret": ret_ax,
    "rng": [rng_before, g.r16(0x53402) << 16 | g.r16(0x53400)],
    "actor_delta": delta,
    "props": chain(far(actor + 0x08)),
    "sched": chain(far(actor + 0x14)),
}))
