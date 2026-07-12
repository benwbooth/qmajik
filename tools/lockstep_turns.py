#!/usr/bin/env python3
"""Per-turn lockstep differ: original (emu_boot --lockstep) vs port
(qmajik lockstep-state), same captured start state, same move keys.

Usage:
  nix-shell -p 'python3.withPackages(ps: [ps.unicorn])' --run \\
    'python3 tools/lockstep_turns.py pgdn,pgdn,home,home nnyy'
(arg1: original key names; arg2: port hjklyubn keys — same moves.)
"""
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STATE = os.path.join(ROOT, "analysis/oracle/lockstep_state_1234.txt")


def main():
    orig_keys = sys.argv[1] if len(sys.argv) > 1 else "pgdn,pgdn,home,home"
    port_keys = sys.argv[2] if len(sys.argv) > 2 else "nnyy"
    tmp = os.environ.get("TMPDIR", "/tmp")
    orig_out = os.path.join(tmp, "lockstep_orig.jsonl")
    subprocess.run(
        ["python3", "-u", os.path.join(ROOT, "tools/emu_boot.py"),
         "--lockstep", orig_keys, orig_out],
        cwd=ROOT, check=True,
    )
    port = subprocess.run(
        ["nix", "develop", "-c", "cargo", "run", "--no-default-features",
         "--", "lockstep-state", STATE, port_keys],
        cwd=ROOT, capture_output=True, text=True, check=True,
    )
    orig = [json.loads(l) for l in open(orig_out)]
    portv = [json.loads(l) for l in port.stdout.splitlines() if l.startswith("{")]
    divergences = 0
    for o, p in zip(orig, portv):
        opos, ppos = (o["px"], o["py"]), (p["px"], p["py"])
        pos_ok = opos == ppos
        rng_ok = o["rng"] == p["rng"]
        if not (pos_ok and rng_ok):
            divergences += 1
        print(f"turn {o['turn']}: pos {'OK ' if pos_ok else 'DIFF'} "
              f"orig {opos} port {ppos} | rng {'OK ' if rng_ok else 'DIFF'} "
              f"orig {o['rng']:#010x} port {p['rng']:#010x}")
    print(f"{divergences} divergent turns of {min(len(orig), len(portv))}")
    return 1 if divergences else 0


if __name__ == "__main__":
    raise SystemExit(main())
