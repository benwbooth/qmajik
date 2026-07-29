#!/usr/bin/env python3
"""List leaf functions that are not ported yet, smallest first.

    tools/nextports.py [count]
"""
import json, re, sys

ported = {int(m.replace("_",""),0) for m in
          re.findall(r"image_offset: (0x[0-9A-Fa-f_]+)", open("crates/port/src/lib.rs").read())}
cg = json.load(open("analysis/callgraph.json"))
try:
    calls = {e["image_offset"]: e["calls"] for e in json.load(open("analysis/entrypoints.json"))["entry_points"]}
except Exception:
    calls = {}

leaves = [f for f in cg["functions"]
          if f["leaf"] and f["walked_cleanly"] and f["image_offset"] not in ported]
leaves.sort(key=lambda f: (f["instructions"], -calls.get(f["image_offset"], 0)))
n = int(sys.argv[1]) if len(sys.argv) > 1 else 20
print(f"{len(leaves)} unported clean leaves; {sum(f['instructions'] for f in leaves)} instructions")
print(" ".join(hex(f["image_offset"]) for f in leaves[:n]))
for f in leaves[:n]:
    print(f"  {f['image_offset']:#07x}  {f['instructions']:>4} instrs  "
          f"{f['callers']:>3} callers  {calls.get(f['image_offset'],0):>6} observed")
