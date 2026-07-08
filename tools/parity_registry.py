#!/usr/bin/env python3
"""1:1 FUNCTION PARITY registry + tracker.

Hard requirement (goal): every reachable original function must have a dedicated
1:1 Rust counterpart that can be INDIVIDUALLY execution-diffed against the
original. Re-decomposition is banned for verifiable code because it destroys the
diff target. This tool is the source of truth for parity progress:

  - Enumerates every REACHABLE game-logic function (dead code excluded - it never
    runs, so it needs no counterpart; listed separately).
  - Marks which have a 1:1 difftest wired (portrun.rs arm + difftest.py descriptor
    keyed by the original flat address).
  - Reports the parity gap: reachable functions still lacking a 1:1 diff.

A function is PARITY-COMPLETE when tools/difftest.py has a descriptor whose name
contains its flat address (0xXXXXX) AND that descriptor passes. This tool checks
wiring; difftest.py checks correctness.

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

# which reachable functions have a 1:1 difftest descriptor (keyed by flat addr)?
difftest = open(os.path.join(ROOT, "tools/difftest.py")).read().lower()
def has_parity(fn):
    return f"0x{fn:05x}" in difftest or f"0x{fn:04x}" in difftest

done = [f for f in reachable if has_parity(f)]
todo = [f for f in reachable if not has_parity(f)]
print(f"REACHABLE game-logic functions (need 1:1 parity): {len(reachable)}")
print(f"  1:1 difftest wired:   {len(done)}")
print(f"  parity GAP (to do):   {len(todo)}")
print(f"DEAD (excluded, never runs): {len(dead)}")
print(f"\nparity = {len(done)}/{len(reachable)} = {100*len(done)//max(1,len(reachable))}%")
if todo:
    print("next 20 to translate 1:1 (by ascending addr):")
    for f in todo[:20]:
        print(f"  0x{f:05x}")
