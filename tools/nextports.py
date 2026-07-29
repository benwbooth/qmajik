#!/usr/bin/env python3
"""List leaf functions that are not ported yet, smallest first.

    tools/nextports.py [count]
"""
import json, re, sys

ported = {int(m.replace("_",""),0) for m in
          re.findall(r"image_offset: (0x[0-9A-Fa-f_]+)", open("crates/dos/src/shims/table.rs").read())}
cg = json.load(open("analysis/callgraph.json"))
# What the game actually runs. Only these need porting to remove the
# interpreter; the rest of the binary is code this program links and never
# enters. See `cargo run -p dos --release --example reached`.
try:
    reached = {e["image_offset"]: e["calls"]
               for e in json.load(open("analysis/reached.json"))["reached"]}
except Exception:
    reached = {}
calls = reached

IMAGE_SEGMENT = 0x0810


def image_offset(entry):
    """Callees are recorded as "segment:offset"; ports are keyed by load-image
    offset. Comparing the two forms directly silently matches nothing, which
    made this tool list leaves while claiming it listed the whole wavefront."""
    segment, offset = (int(part, 16) for part in entry.split(":"))
    return ((segment - IMAGE_SEGMENT) << 4) + offset


# Anything whose callees are all ported is portable now, not just leaves: the
# wavefront moves up the call graph as the layer below it lands.
leaves = [f for f in cg["functions"]
          if f["walked_cleanly"] and f["image_offset"] not in ported
          and all(image_offset(c) in ported for c in f["callees"])
          and not f["indirect_sites"]
          # Only what runs: porting the rest changes nothing about whether the
          # interpreter can go.
          and (not reached or f["image_offset"] in reached)]
# Hottest first: dynamic weight is what removing the interpreter actually needs.
leaves.sort(key=lambda f: -calls.get(f["image_offset"], 0) * f["instructions"])
n = int(sys.argv[1]) if len(sys.argv) > 1 else 20
print(f"{len(leaves)} portable now and actually reached; "
      f"{sum(f['instructions'] for f in leaves)} instructions")
print(" ".join(hex(f["image_offset"]) for f in leaves[:n]))
for f in leaves[:n]:
    print(f"  {f['image_offset']:#07x}  {f['instructions']:>4} instrs  "
          f"{f['callers']:>3} callers  {calls.get(f['image_offset'],0):>6} observed")
