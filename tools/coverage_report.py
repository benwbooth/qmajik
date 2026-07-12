#!/usr/bin/env python3
"""Original-code coverage report (axis F): union the QMAJIK_COVERAGE
block dumps and map executed blocks onto the function census
(docs/parity-symbols.csv) — per-function hit/miss plus the dark-region
inventory (unexecuted census functions, largest first by span to the
next function).

Usage:
  QMAJIK_COVERAGE=/tmp/cov.txt <unicorn python> tools/... (any oracle run)
  python3 tools/coverage_report.py /tmp/cov1.txt [/tmp/cov2.txt ...]
"""
import csv
import sys

blocks = set()
for path in sys.argv[1:]:
    for line in open(path):
        line = line.strip()
        if line:
            blocks.add(int(line, 0))
print(f"executed blocks (union): {len(blocks)}")

rows = []
for r in csv.DictReader(open("docs/parity-symbols.csv")):
    try:
        rows.append((int(r["flat_hex"], 16), r["semantic_name"], r.get("port_depth", "")))
    except (KeyError, ValueError):
        continue
rows.sort()

hit, dark = [], []
for i, (addr, name, depth) in enumerate(rows):
    end = rows[i + 1][0] if i + 1 < len(rows) else addr + 0x400
    n = sum(1 for b in blocks if addr <= b < end)
    (hit if n else dark).append((addr, name, end - addr, n))

print(f"census functions executed: {len(hit)}/{len(rows)}"
      f" = {100 * len(hit) // max(1, len(rows))}%")
print("\nDARK REGIONS (unexecuted census functions, largest span first):")
for addr, name, span, _ in sorted(dark, key=lambda t: -t[2])[:30]:
    print(f"  {addr:#07x} {name:<50} span {span:#x}")
print(f"  ... {max(0, len(dark) - 30)} more")

# blocks outside any census function (gaps the census never named)
named = [(a, rows[i + 1][0] if i + 1 < len(rows) else a + 0x400)
         for i, (a, _, _) in enumerate(rows)]
lo, hi = rows[0][0], named[-1][1]
stray = sorted(b for b in blocks if b < lo or b >= hi)
print(f"\nexecuted blocks outside the census range: {len(stray)}")
