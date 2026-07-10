#!/usr/bin/env python3
"""Typed-port coverage registry + tracker.

Goal: every reachable game-logic original has a **named typed Rust port**.
Accuracy-done means `port_depth=full` (end-to-end body), not a thin extract.
Flat addresses stay in docs / difftest titles for tracking only.
See docs/porting-standard.md.

Wiring inventory (legacy):
  - tools/difftest.py has a descriptor whose name contains its flat address, OR
  - docs/parity-symbols.csv lists it with status `ported` / `verified` / `typed`.

Accuracy depth (primary metric):
  - `full`     — end-to-end typed port + unit tests and/or scenario oracle
  - `extract`  — typed gate/formula only; parent body incomplete
  - `platform` — DOS/BIOS/BGI stub (out of game-logic accuracy scope)
  - `gap`      — reachable game-logic with no full port yet

Run: python3 tools/parity_registry.py
"""
import re, collections, csv, struct, os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
data = open(os.path.join(ROOT, "analysis/disasm/majik/raw/majik_load.bin"), "rb").read()
asm = open(os.path.join(ROOT, "analysis/disasm/majik/raw/majik.ndisasm.asm")).read().splitlines()

# call graph (far + near) for reachability
cg = collections.defaultdict(set); cur = None
for line in asm:
    m = re.match(r"^([0-9A-Fa-f]{8})\s", line)
    if not m: continue
    if line.rstrip().endswith("push bp"): cur = int(m.group(1), 16)
    cm = re.search(r"call word 0x([0-9a-f]+):word 0x([0-9a-f]+)", line)
    if cm and cur is not None: cg[cur].add(int(cm.group(1), 16) * 16 + int(cm.group(2), 16))
    nm = re.search(r"call 0x([0-9a-f]+)\b", line)
    if nm and cur is not None and 'word' not in line: cg[cur].add(int(nm.group(1), 16))

CB = 0x4e121
roots = set()
for s in range(177):
    o, g = struct.unpack('<HH', data[CB + s * 4:CB + s * 4 + 4]); roots.add(g * 16 + o)
farptr = set()
for a in range(0, len(data) - 4, 2):
    o, s = struct.unpack('<HH', data[a:a + 4]); t = s * 16 + o
    if 0x1000 < t < 0x40000: farptr.add(t)
reach = set(roots | farptr); fr = set(reach); d = 0
while fr and d < 20:
    n = set()
    for f in fr:
        for t in cg.get(f, ()):
            if t not in reach: reach.add(t); n.add(t)
    fr = n; d += 1

rows = [r for r in csv.DictReader(open(os.path.join(ROOT, 'docs/function-census.csv'))) if r['class'] == 'game']
game = set(int(r['flat_hex'], 16) for r in rows)
reachable = sorted(game & reach)
dead = sorted(game - reach)

difftest = open(os.path.join(ROOT, "tools/difftest.py")).read().lower()

symbols = {}
sym_path = os.path.join(ROOT, "docs/parity-symbols.csv")
if os.path.exists(sym_path):
    for r in csv.DictReader(open(sym_path)):
        try:
            flat = int(r["flat_hex"], 16)
        except (KeyError, ValueError):
            continue
        symbols[flat] = r

def has_difftest(fn):
    return f"0x{fn:05x}" in difftest or f"0x{fn:04x}" in difftest

def has_symbol(fn):
    row = symbols.get(fn)
    if not row:
        return False
    return row.get("status", "").lower() in ("ported", "verified", "typed")

def port_depth(fn):
    row = symbols.get(fn)
    if not row:
        return None
    d = (row.get("port_depth") or "").strip().lower()
    if d in ("full", "extract", "platform"):
        return d
    # Legacy rows without port_depth: treat as extract unless platform-ish.
    if fn >= 0x3ed00:
        return "platform"
    return "extract"

def is_wired(fn):
    return has_difftest(fn) or has_symbol(fn)

wired = [f for f in reachable if is_wired(f)]
unwired = [f for f in reachable if not is_wired(f)]
typed = [f for f in wired if has_symbol(f) and symbols[f].get("module") not in ("parity", "")]
mem_only = [f for f in wired if has_difftest(f) and not has_symbol(f)]

full = [f for f in reachable if port_depth(f) == "full"]
extract = [f for f in reachable if port_depth(f) == "extract"]
platform = [f for f in reachable if port_depth(f) == "platform"]
# Accuracy gap: reachable game-logic that is not full and not platform.
accuracy_gap = [f for f in reachable if port_depth(f) not in ("full", "platform")]

print(f"REACHABLE game-logic functions: {len(reachable)}")
print(f"ACCURACY (port_depth):")
print(f"  full:                          {len(full)}")
print(f"  extract (not accuracy-done):   {len(extract)}")
print(f"  platform (stubbed, N/A):       {len(platform)}")
print(f"  gap (no full port yet):        {len(accuracy_gap)}")
print(f"  accuracy = {len(full)}/{len(reachable) - len(platform)} game-logic "
      f"({100 * len(full) // max(1, len(reachable) - len(platform))}%)")
print(f"WIRING inventory (not the finish line):")
print(f"  wired (difftest and/or symbols): {len(wired)}")
print(f"  unwired:                         {len(unwired)}")
print(f"  symbols with typed module:       {len(typed)}")
print(f"  difftest-only (often Mem twins): {len(mem_only)}")
print(f"DEAD (excluded, never runs): {len(dead)}")
print("standard: docs/porting-standard.md (full end-to-end ports; extracts ≠ done)")
if accuracy_gap:
    print("next 20 accuracy gaps (by ascending addr):")
    for f in accuracy_gap[:20]:
        d = port_depth(f) or "gap"
        name = symbols[f]["semantic_name"] if f in symbols else "-"
        print(f"  0x{f:05x}  [{d}]  {name}")
