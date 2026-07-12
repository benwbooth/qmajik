#!/usr/bin/env python3
"""Lockstep mapgen adjudication: boot the ORIGINAL to in-game via emu_boot
(real init path — no synthetic environments, no neutered stubs), record the
RNG seed at 0x9e77 mapgen entry, dump the true terrain grid, then run the
PORT's generator with exactly that seed and diff cell-by-cell.

This is the ground truth the histogram probe re-anchors to.

Run:
  nix-shell -p 'python3.withPackages(ps: [ps.unicorn])' --run \\
    'python3 tools/lockstep_mapgen.py [menu_seed]'
"""
import os
import subprocess
import sys
from collections import Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

from emu_boot import boot_to_game, grid_flat  # noqa: E402


def original_grid(menu_seed):
    g = boot_to_game(seed=menu_seed)
    base = grid_flat(g)
    grid = [
        [g.r16(base + x * 0x190 + y * 8 + 6) for y in range(50)]
        for x in range(100)
    ]
    return grid, g.seed_at_mapgen


def port_grid(mapgen_seed):
    """Run the port's generator via the test harness RUST_MAPOUT hook."""
    out = os.path.join(os.environ.get("TMPDIR", "/tmp"), f"portmap_{mapgen_seed:#x}.csv")
    env = dict(os.environ, RUST_MAPOUT=out, RUST_MAPSEED=f"{mapgen_seed:#x}")
    subprocess.run(
        ["nix", "develop", "-c", "cargo", "test", "--no-default-features",
         "--lib", "mapgen_histogram_probe", "--", "--nocapture"],
        cwd=ROOT, env=env, capture_output=True,
    )
    with open(out) as f:
        return [[int(v) for v in line.strip().split(",")] for line in f]


def norm(v):
    return 3 if v == 0 else v  # void-0 ≡ wall-3


def main():
    menu_seed = int(sys.argv[1], 0) if len(sys.argv) > 1 else 0x1234
    grid, mapgen_seed = original_grid(menu_seed)
    hist = Counter(norm(v) for row in grid for v in row)
    print(f"ORIGINAL real-init grid (menu seed {menu_seed:#x}, "
          f"mapgen-entry seed {mapgen_seed:#010x}): {dict(sorted(hist.items()))}")
    pg = port_grid(mapgen_seed)
    phist = Counter(norm(v) for row in pg for v in row)
    print(f"PORT generate_map({mapgen_seed:#010x}): {dict(sorted(phist.items()))}")
    diffs = [
        (x, y, norm(grid[x][y]), norm(pg[x][y]))
        for x in range(100)
        for y in range(50)
        if norm(grid[x][y]) != norm(pg[x][y])
    ]
    print(f"{len(diffs)} differing cells")
    for d in diffs[:12]:
        print(f"  x={d[0]} y={d[1]} original={d[2]} port={d[3]}")
    return 0 if not diffs else 1


if __name__ == "__main__":
    raise SystemExit(main())
