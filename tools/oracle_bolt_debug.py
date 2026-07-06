#!/usr/bin/env python3
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from oracle_bolt_check import run, port_rand

for seed, m, hp in [(1, 5, 40), (4660, 5, 40), (77, 20, 40), (500, 20, 40), (9001, 40, 60)]:
    got_hp, got_seed = run(seed, m, hp)
    # replay the stream to the end seed
    s = seed; rolls = []
    while s != got_seed and len(rolls) < 30:
        s, raw = port_rand(s)
        rolls.append(raw)
    d4 = [r % 4 + 1 for r in rolls]
    d5 = [r % 5 + 1 for r in rolls]
    print(f"seed={seed} M={m}: dmg={hp-got_hp} draws={len(rolls)} d4={d4} sum4={sum(d4)} d5={d5} sum5={sum(d5)}")
