#!/usr/bin/env python3
"""Map every recomp/source fragment to the translation unit(s) including it.

The build compiles ~19 umbrella TUs (recomp/program.json sources); each
umbrella #includes many fragment .c files. Renames inside a fragment
require recompiling its host TU(s), and identifiers must stay consistent
across every fragment of a TU. Prints: fragment -> TU list, then
fragments shared by more than one TU.
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "recomp" / "source"


def includes(path):
    out = []
    for m in re.finditer(r'#include\s+"([^"]+)"',
                         path.read_text(errors="replace")):
        p = SRC / m.group(1)
        if p.exists():
            out.append(p)
    return out


def main():
    prog = json.loads((ROOT / "recomp" / "program.json").read_text())
    tus = set()

    def walk(o):
        if isinstance(o, dict):
            for k, v in o.items():
                if k == "source" and isinstance(v, str) and v.endswith(".c"):
                    tus.add(v)
                walk(v)
        elif isinstance(o, list):
            for x in o:
                walk(x)

    walk(prog)
    owner = {}
    for tu in sorted(tus):
        tu_path = ROOT / tu
        name = tu_path.stem
        seen = set()
        stack = [tu_path]
        while stack:
            p = stack.pop()
            if p in seen:
                continue
            seen.add(p)
            for inc in includes(p):
                stack.append(inc)
        for p in seen:
            owner.setdefault(p.name, []).append(name)
    if "--json" in sys.argv:
        print(json.dumps(owner, indent=0, sort_keys=True))
        return
    for frag in sorted(owner):
        print(f"{frag}: {' '.join(sorted(owner[frag]))}")
    shared = {f: t for f, t in owner.items() if len(t) > 1}
    print(f"\n{len(owner)} fragments, {len(shared)} shared by multiple TUs:")
    for f, t in sorted(shared.items()):
        print(f"  {f}: {' '.join(sorted(t))}")


if __name__ == "__main__":
    main()
