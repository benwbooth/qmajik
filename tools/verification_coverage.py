#!/usr/bin/env python3
"""Quantify how much of the game-logic surface is EXECUTION-differentially-
verified against the original: functions with an oracle/difftest citation, PLUS
functions transitively exercised (and thus their contribution verified) by a
fuzz-verified orchestrator whose end-to-end output matched the original.
"""
import re, collections, csv, os
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
cg=collections.defaultdict(set); cur=None
for line in open(os.path.join(ROOT,"analysis/disasm/majik/raw/majik.ndisasm.asm")):
    m=re.match(r"^([0-9A-Fa-f]{8})\s", line)
    if not m: continue
    a=int(m.group(1),16)
    if line.rstrip().endswith("push bp"): cur=a
    cm=re.search(r"call word 0x([0-9a-f]+):word 0x([0-9a-f]+)", line)
    if cm and cur is not None: cg[cur].add(int(cm.group(1),16)*16+int(cm.group(2),16))
import csv as _c
_rows=[r for r in _c.DictReader(open(os.path.join(ROOT,'docs/function-census.csv'))) if r['class']=='game']
ORACLE={int(r['flat_hex'],16) for r in _rows if r['oracle']=='1'}
FUZZROOTS={0x3F00E,0x7A53,0x05923,0x04B4D,0x3547A,0x3506D,0x2DFF6,0x2DF97,0x28448,
  0x34693,0x2F61C,0x21F41,0x2C2F2,0x2C1B8,0x2C445,0x247B2,0x24B5D,0x2FC35,
  0x221E3,0x22631,0x25826,0x10BA4,0x10ECB,0x2D25C}
roots=ORACLE|FUZZROOTS
seen=set(roots); fr=set(roots); d=0
while fr and d<8:
    nxt=set()
    for f in fr:
        for t in cg.get(f,()):
            if t not in seen and 0x1000<t<0x40000: seen.add(t); nxt.add(t)
    fr=nxt; d+=1
rows=[r for r in csv.DictReader(open(os.path.join(ROOT,'docs/function-census.csv'))) if r['class']=='game']
game=set(int(r['flat_hex'],16) for r in rows)
oracle=set(int(r['flat_hex'],16) for r in rows if r['oracle']=='1')
diffv=game & seen
ported=set(int(r['flat_hex'],16) for r in rows if r['ported']=='1')
un=game-diffv; un_ported=[f for f in un if f in ported]
print(f"game-logic functions: {len(game)}")
print(f"  execution-diff-verified vs original: {len(diffv)} ({100*len(diffv)//len(game)}%)")
print(f"  ported (Rust, unit-testable): {len(ported)} ({100*len(ported)//len(game)}%)")
print(f"  ported but NOT execution-verified (adapter backlog): {len(un_ported)}")
print(f"  RE'd/dead, not execution-verified: {len(un)-len(un_ported)}")
