#!/usr/bin/env python3
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from oracle_melee_check import run_case, port_rand

def first_roll(seed):
    _, raw = port_rand(seed)
    return raw % 100 + 1

for to_hit in (6, 50, 95):
    # collect (roll, hit) pairs across seeds
    seen = {}
    for seed in range(1, 400):
        r = first_roll(seed)
        if r in seen:
            continue
        ax = run_case(seed, to_hit)
        seen[r] = (ax != 0)
        if len(seen) >= 100:
            break
    hits = sorted(r for r, h in seen.items() if h)
    misses = sorted(r for r, h in seen.items() if not h)
    print(f"to_hit={to_hit}: max hit roll={hits[-1] if hits else None} "
          f"min miss roll={misses[0] if misses else None}")
