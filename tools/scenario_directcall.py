#!/usr/bin/env python3
"""Direct in-state calls for the remaining dark helpers (axis F3):
load the booted snapshot, wire the minimal record state each function
walks (e.g. the +0x10 target link), call the ORIGINAL entry, and print
the observable contract (AX, RNG delta) as the port-verification oracle.

Usage: <unicorn python> tools/scenario_directcall.py <snapshot> <name>
Names: abs_delta | recovery_band | pit_divisor | fill_terrain2
"""
import json
import sys

sys.path.insert(0, 'tools')
from emu_boot import load_snapshot

DS = 0x40570
snap, name = sys.argv[1], sys.argv[2]
g = load_snapshot(snap)


def far(flat):
    return g.r16(flat) + g.r16(flat + 2) * 16


player = far(DS + 0x143)
# first creature on the walk list after the player
creature = far(far(DS + 0x13F))

out = {"name": name}
rng0 = g.r16(0x53402) << 16 | g.r16(0x53400)

if name == "abs_delta":
    # 0x1aa13: reads arg-pair's +0x2b/+0x2c and its +0x10 target's — the
    # teleport-family |delta| >= threshold gate. Wire player.+0x10 to the
    # first creature, call with (player_pair, threshold).
    g.w16(player + 0x10, creature & 0xF)
    g.w16(player + 0x12, creature >> 4)
    cases = []
    for thresh in (1, 3, 10, 60):
        ax, _ = g.call_far(0x1AA13, [player & 0xF, player >> 4, thresh, 0])
        cases.append({"thresh": thresh, "ax": ax})
    out["player_xy"] = [g.r8(player + 0x2B), g.r8(player + 0x2C)]
    out["creature_xy"] = [g.r8(creature + 0x2B), g.r8(creature + 0x2C)]
    out["cases"] = cases
elif name == "recovery_band":
    # 0x11782 (0f48:2302): active-target magic-recovery fifth-band —
    # walks arg's +0x14 descriptor byte +0x9 and the +0x10 target's.
    g.w16(player + 0x10, creature & 0xF)
    g.w16(player + 0x12, creature >> 4)
    ax, dx = g.call_far(0x11782, [player & 0xF, player >> 4])
    out["ax"], out["dx"] = ax, dx
elif name == "pit_divisor":
    # 0x3f380: the PC-speaker pit divisor (platform). Scalar frequency.
    cases = []
    for freq in (0, 1, 100, 440, 1000, 4000):
        ax, _ = g.call_far(0x3F380, [freq])
        cases.append({"freq": freq, "ax": ax})
    out["cases"] = cases
elif name == "fill_terrain2":
    # 0x096b7: fill every map tile's word6 with terrain 2 (mapgen
    # primitive; port map::fill_all_tiles_terrain_2 unit-tested). Call,
    # then verify the whole grid reads 2.
    ax, _ = g.call_far(0x096B7, [], cs=0)
    grid = far(DS + 0x108)
    vals = {g.r16(grid + x * 0x190 + y * 8 + 6) for x in range(100) for y in range(50)}
    out["grid_word6_values_after"] = sorted(vals)
elif name == "famine_driver":
    # 0x0ac58: the famine mapgen path (border fill 0x97c6, then the
    # room/alt/small box grid over a 4x9 region walk). Normalize the
    # grid (fill_all_tiles_terrain_2), pin the RNG, run the driver, and
    # dump the whole word6 grid — the PORT's famine_region_driver with
    # the same seed must reproduce it byte-exactly.
    g.call_far(0x096B7, [], cs=0)
    g.w16(0x53400, 0x5678)
    g.w16(0x53402, 0)
    rng0 = 0x5678
    g.trace_draws = True
    g.draw_log.clear()
    g.call_far(0x0AC58, [], cs=0, max_insns=200_000_000)
    out["draws"] = [[limit, f"{s:#010x}", f"{caller:#07x}"]
                    for limit, s, caller, _c, _a in g.draw_log]
    grid = far(DS + 0x108)
    out["grid"] = [
        [g.r16(grid + x * 0x190 + y * 8 + 6) for y in range(50)]
        for x in range(100)
    ]
else:
    raise SystemExit(f"unknown scenario {name}")

out["rng"] = [rng0, g.r16(0x53402) << 16 | g.r16(0x53400)]
print(json.dumps(out))
