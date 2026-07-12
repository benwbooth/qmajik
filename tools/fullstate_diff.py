#!/usr/bin/env python3
"""Full-state differ (axis E): the booted original's per-turn record
graph (tools/fullstate_capture.py) vs the port's QMAJIK_FULLSTATE dump.

Compares, per turn:
  - actor positions/due by walk index (hp intentionally excluded: the
    original stores damage-taken at +0x10, the port stores hit points);
  - each actor's child multiset by (kind, cb, code) triple;
  - the global item-child multiset by (kind, cb, code).
Reports divergence CLASSES with counts — the convergence work queue.

Usage: fullstate_diff.py <orig.json> <port.json>
"""
import json
import sys
from collections import Counter

orig = json.load(open(sys.argv[1]))
port = json.load(open(sys.argv[2]))
assert len(orig) == len(port), (len(orig), len(port))

failures = 0
for t, (o, p) in enumerate(zip(orig, port)):
    msgs = []
    if len(o["actors"]) != len(p["actors"]):
        msgs.append(f"actor count {len(o['actors'])} vs {len(p['actors'])}")
    pos_bad = sum(
        1
        for a, b in zip(o["actors"], p["actors"])
        if (a["x"], a["y"], a["due"]) != (b["x"], b["y"], b["due"])
    )
    if pos_bad:
        msgs.append(f"{pos_bad} actors diverge on (x,y,due)")
    # actor child multisets
    ch_bad = 0
    diff_kinds = Counter()
    for a, b in zip(o["actors"], p["actors"]):
        oc = Counter((c["kind"], c["cb"], c["code"]) for c in a["props"] + a["sched"])
        pc = Counter((c[0], c[1], c[2]) for c in b["ch"])
        if oc != pc:
            ch_bad += 1
            for k in (oc - pc):
                diff_kinds[("orig-only",) + k] += (oc - pc)[k]
            for k in (pc - oc):
                diff_kinds[("port-only",) + k] += (pc - oc)[k]
    if ch_bad:
        msgs.append(f"{ch_bad} actors diverge on child multisets")
    oi = Counter(
        (c["kind"], c["cb"], c["code"]) for i in o["items"] for c in i["children"]
    )
    pi = Counter((c[0], c[1], c[2]) for i in p["items"] for c in i["ch"])
    if oi != pi:
        extra_o = sum((oi - pi).values())
        extra_p = sum((pi - oi).values())
        msgs.append(f"item children: {extra_o} orig-only, {extra_p} port-only")
    status = "CLEAN" if not msgs else "; ".join(msgs)
    print(f"turn {t}: {status}")
    if msgs:
        failures += 1
        if t == 0 and diff_kinds:
            print("  top actor-child divergence triples (kind, cb, code):")
            for k, n in diff_kinds.most_common(10):
                print(f"    {k}: {n}")

print("CLEAN (full state exact)" if failures == 0 else
      f"DIVERGENT on {failures}/{len(orig)} turns — the work queue above")
sys.exit(0 if failures == 0 else 1)
