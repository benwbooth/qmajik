#!/usr/bin/env python3
"""Build a call graph for the functions the game actually uses.

Entry points come from `cargo run -p dos --release --example leafscan`, which
records every call the game makes while being played. Those are observed facts
rather than guesses: each one was called, so each is definitely a function and
definitely reachable.

From each entry this walks the code, following branches within the function
until every path reaches a return, and records what it calls. The result is a
porting order. Leaves come first, because a function that calls nothing can be
ported without anything else being ported first; then functions whose callees
are all done, and so on up.

    nix develop -c python3 tools/callgraph.py
"""
import json
import os
import sys
from collections import defaultdict

from capstone import CS_ARCH_X86, CS_MODE_16, Cs

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, "original/game/qmajik/MAJIK.EXE")
ENTRY_POINTS = os.path.join(ROOT, "analysis/entrypoints.json")
OUT = os.path.join(ROOT, "analysis/callgraph.json")

# Beyond this many instructions we are not looking at one function any more,
# almost certainly because a computed jump took the walk somewhere unrelated.
MAX_INSTRUCTIONS = 4000

RETURNS = {"ret", "retf", "iret"}
# Capstone spells the far forms with a leading l, and this binary is large
# model, so most of its calls are far ones.
CALLS = {"call", "lcall"}
UNCONDITIONAL = {"jmp", "ljmp"}


def load_image():
    with open(EXE, "rb") as f:
        data = f.read()
    header_paragraphs = int.from_bytes(data[8:10], "little")
    return data[header_paragraphs * 16 :]


def walk(md, image, segment, offset, image_segment):
    """Follow one function, returning (call targets, instruction count, ends_properly).

    Branch targets inside the function are queued rather than followed
    recursively, so a function is covered rather than just its first path.
    """
    # The image begins at image_segment:0000, so a segment's paragraphs have
    # to be measured from there rather than from physical zero.
    base = (segment - image_segment) << 4
    seen = set()
    pending = [offset]
    calls = set()
    tail_jumps = set()
    count = 0
    complete = True

    while pending:
        at = pending.pop()
        while True:
            if at in seen:
                break
            seen.add(at)
            addr = base + at
            if addr >= len(image):
                complete = False
                break
            chunk = image[addr : addr + 16]
            decoded = list(md.disasm(chunk, at, count=1))
            if not decoded:
                complete = False
                break
            insn = decoded[0]
            count += 1
            if count > MAX_INSTRUCTIONS:
                complete = False
                break

            mnemonic = insn.mnemonic

            if mnemonic in RETURNS:
                break

            if mnemonic in CALLS:
                target = call_target(insn, segment, image_segment)
                if target is not None:
                    calls.add(target)
                else:
                    # An indirect call: the target is in a register or a table,
                    # so it cannot be resolved without running the program.
                    calls.add(("indirect", 0))
                at += insn.size
                continue

            if mnemonic in UNCONDITIONAL:
                target = branch_target(insn)
                if target is None:
                    complete = False
                    break
                if mnemonic == "ljmp":
                    # A jump out of the segment ends this function; whatever it
                    # lands on is really a separate function reached by a tail
                    # call.
                    tail_jumps.add(target)
                    break
                at = target
                continue

            if mnemonic.startswith("j") or mnemonic.startswith("loop"):
                target = branch_target(insn)
                if target is not None:
                    pending.append(target)
                at += insn.size
                continue

            at += insn.size

    return calls, tail_jumps, count, complete


def branch_target(insn):
    op = insn.op_str.strip()
    if op.startswith("0x"):
        try:
            return int(op, 16)
        except ValueError:
            return None
    return None


def call_target(insn, segment, image_segment):
    """Resolve a call to a runtime (segment, offset) pair, or None if indirect.

    A far call names its segment as an immediate, but the image on disk is
    unrelocated, so those immediates are relative to the load address and the
    load segment has to be added back to compare them with anything observed
    at run time. A near call stays in the segment it was made from, which is
    already a runtime value.
    """
    op = insn.op_str.strip()
    if insn.mnemonic == "lcall":
        if "," not in op:
            return None
        left, right = op.split(",", 1)
        try:
            return (int(left.strip(), 0) + image_segment, int(right.strip(), 0))
        except ValueError:
            return None
    if op.startswith("0x"):
        try:
            return (segment, int(op, 16))
        except ValueError:
            return None
    return None


def main():
    if not os.path.exists(ENTRY_POINTS):
        sys.exit(
            "no analysis/entrypoints.json; run:\n"
            "  cargo run -p dos --release --example leafscan"
        )
    with open(ENTRY_POINTS) as f:
        found = json.load(f)

    image = load_image()
    image_segment = found["image_segment"]
    md = Cs(CS_ARCH_X86, CS_MODE_16)

    known = {(e["segment"], e["offset"]): e for e in found["entry_points"]}
    graph = {}

    for key, entry in known.items():
        segment, offset = key
        calls, tail_jumps, size, complete = walk(md, image, segment, offset, image_segment)
        resolved = sorted(c for c in calls if c != ("indirect", 0))
        graph[key] = {
            "segment": segment,
            "offset": offset,
            "image_offset": entry["image_offset"],
            "calls": entry["calls"],
            "callers": entry["callers"],
            "far": entry["far"],
            "instructions": size,
            "walked_cleanly": complete,
            "indirect_calls": ("indirect", 0) in calls,
            "callees": resolved,
            "tail_jumps": sorted(tail_jumps),
        }

    # A leaf calls nothing at all -- not even indirectly, since an indirect
    # call could go anywhere and cannot be assumed harmless.
    leaves = [
        k
        for k, v in graph.items()
        if not v["callees"] and not v["indirect_calls"] and v["walked_cleanly"]
    ]

    payload = {
        "image_segment": image_segment,
        "functions": [
            {
                "entry": f"{k[0]:04X}:{k[1]:04X}",
                **{x: y for x, y in v.items() if x not in ("callees", "tail_jumps")},
                "callees": [f"{s:04X}:{o:04X}" for s, o in v["callees"]],
                "tail_jumps": [f"{t:04X}" for t in v["tail_jumps"]],
                "leaf": k in set(leaves),
            }
            for k, v in sorted(graph.items(), key=lambda kv: -kv[1]["calls"])
        ],
    }
    with open(OUT, "w") as f:
        json.dump(payload, f, indent=1)

    total = len(graph)
    clean = sum(1 for v in graph.values() if v["walked_cleanly"])
    print(f"{total} functions the game called; {clean} walked cleanly to a return")
    print(f"{len(leaves)} are leaves (call nothing, so portable on their own)")
    print(f"wrote {OUT}")

    print("\nleaves, most-called first -- this is the porting order:")
    print(f"{'entry':>11} {'calls':>8} {'callers':>8} {'insns':>6}  {'abi':>4}  image offset")
    ranked = sorted(leaves, key=lambda k: -graph[k]["calls"])
    for key in ranked[:25]:
        v = graph[key]
        print(
            f"  {key[0]:04X}:{key[1]:04X} {v['calls']:>8} {v['callers']:>8} "
            f"{v['instructions']:>6}  {'far' if v['far'] else 'near':>4}  {v['image_offset']:#07x}"
        )


if __name__ == "__main__":
    main()
