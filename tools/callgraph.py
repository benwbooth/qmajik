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

# A switch compiles to a bounds check, a doubling of the index, and an indexed
# jump whose table the compiler places immediately after the instruction. The
# jump is five bytes, so a displacement of exactly that much past the jump is
# the signature.
SWITCH_TABLE_AFTER_JUMP = 5
# A switch with more cases than this is not something this compiler emits, so
# a larger count means the bounds check was misread.
MAX_SWITCH_CASES = 256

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
    indirect = []
    tail_jumps = set()
    count = 0
    complete = True
    reason = None
    switches = []
    # The case count comes from the bounds check just before the jump.
    last_bound = None

    while pending:
        at = pending.pop()
        while True:
            if at in seen:
                break
            seen.add(at)
            addr = base + at
            if addr >= len(image):
                complete = False
                reason = reason or f"ran past the end of the image at {at:04X}"
                break
            chunk = image[addr : addr + 16]
            decoded = list(md.disasm(chunk, at, count=1))
            if not decoded:
                complete = False
                reason = reason or (
                    f"undecodable bytes at {at:04X}: "
                    + " ".join(f"{b:02X}" for b in chunk[:6])
                )
                break
            insn = decoded[0]
            count += 1
            if count > MAX_INSTRUCTIONS:
                complete = False
                reason = reason or "exceeded the instruction budget"
                break

            mnemonic = insn.mnemonic

            if mnemonic == "cmp":
                bound = compare_immediate(insn)
                if bound is not None:
                    last_bound = bound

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
                    indirect.append(f"{at:04X} {insn.mnemonic} {insn.op_str}")
                at += insn.size
                continue

            if mnemonic in UNCONDITIONAL:
                # A far jump naming its target outright is a tail call, and has
                # to be recognised before the indirect handling below.
                if mnemonic == "ljmp":
                    far = far_immediate(insn, image_segment)
                    if far is not None:
                        tail_jumps.add(far[1])
                        calls.add(far)
                        break
                target = branch_target(insn)
                if target is None:
                    cases = switch_targets(md, image, base, insn, at, last_bound)
                    if cases:
                        switches.append((at, len(cases)))
                        pending.extend(cases)
                        break
                    complete = False
                    reason = reason or (
                        f"computed jump at {at:04X}: {insn.mnemonic} {insn.op_str}"
                    )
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

    return calls, indirect, tail_jumps, count, complete, reason, switches


def far_immediate(insn, image_segment):
    """A far jump or call naming its target outright, as runtime values.

    Capstone separates the segment from the offset with a comma for `lcall`
    and a colon for `ljmp`, so both are accepted. The segment is unrelocated in
    the file, so the load segment is added back.
    """
    op = insn.op_str.strip()
    if "[" in op:
        return None
    for separator in (",", ":"):
        if separator in op:
            left, right = op.split(separator, 1)
            try:
                return (int(left.strip(), 0) + image_segment, int(right.strip(), 0))
            except ValueError:
                return None
    return None


def compare_immediate(insn):
    """The immediate of `cmp <something>, N`, which bounds a switch."""
    parts = insn.op_str.rsplit(",", 1)
    if len(parts) != 2:
        return None
    try:
        return int(parts[1].strip(), 0)
    except ValueError:
        return None


def switch_targets(md, image, base, insn, at, bound):
    """Resolve an indexed jump into the list of cases it can reach.

    The table follows the jump instruction, and the preceding bounds check
    gives its length. Every entry has to look like a plausible offset in the
    same segment, or the bounds check was not what it appeared to be and
    guessing would invent edges that do not exist.
    """
    if bound is None or bound < 0 or bound >= MAX_SWITCH_CASES:
        return []
    op = insn.op_str
    if "cs:[" not in op or "+" not in op:
        return []
    try:
        displacement = int(op.rsplit("+", 1)[1].strip(" ]"), 0)
    except ValueError:
        return []
    inline = displacement == at + SWITCH_TABLE_AFTER_JUMP

    cases = []
    for case in range(bound + 1):
        entry = base + displacement + 2 * case
        if entry + 2 > len(image):
            return []
        cases.append(int.from_bytes(image[entry : entry + 2], "little"))
    if inline:
        # With the table inline, every case must land past it, which is where
        # the compiler puts the bodies.
        table_end = displacement + 2 * (bound + 1)
        if any(c < table_end for c in cases):
            return []
    elif not all(decodes_as_code(md, image, base, c) for c in cases):
        # Without that signature there is nothing structural to confirm the
        # bounds check belonged to this jump, so require every case to look
        # like code. Guessing here would invent edges that do not exist.
        return []
    return cases


def decodes_as_code(md, image, base, offset, instructions=4):
    """Whether a run of valid instructions starts here."""
    addr = base + offset
    if addr < 0 or addr + 16 > len(image):
        return False
    decoded = list(md.disasm(image[addr : addr + 32], offset, count=instructions))
    return len(decoded) == instructions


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
        return far_immediate(insn, image_segment)
    if op.startswith("0x"):
        try:
            return (segment, int(op, 16))
        except ValueError:
            return None
    return None


def relocated_addresses():
    """Every image address whose word DOS patches with the load segment.

    A table of far pointers shows up here as a run of relocations two bytes
    apart in each entry, which is what bounds it without having to guess.
    """
    with open(EXE, "rb") as f:
        data = f.read()
    count = int.from_bytes(data[6:8], "little")
    table = int.from_bytes(data[0x18:0x1A], "little")
    out = set()
    for i in range(count):
        at = table + 4 * i
        offset = int.from_bytes(data[at : at + 2], "little")
        segment = int.from_bytes(data[at + 2 : at + 4], "little")
        out.add((segment << 4) + offset)
    return out


def read_dispatch_table(image, segment, offset, image_segment, relocated):
    """Read a table of far function pointers, using relocations for its length.

    Each entry is four bytes, and the segment half of every live entry is
    relocated, so the table runs until an entry that is not.
    """
    base = (segment << 4) + offset
    entries = []
    index = 0
    while True:
        at = base + 4 * index
        if at + 4 > len(image):
            break
        # Index zero is a null placeholder the calling code guards against, so
        # it is not relocated and must not end the table.
        if index > 0 and (at + 2) not in relocated:
            break
        target_offset = int.from_bytes(image[at : at + 2], "little")
        target_segment = int.from_bytes(image[at + 2 : at + 4], "little")
        entries.append((target_segment + image_segment, target_offset))
        index += 1
        if index > 4096:
            break
    return entries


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
        calls, indirect, tail_jumps, size, complete, reason, switches = walk(
            md, image, segment, offset, image_segment
        )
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
            "indirect_sites": indirect,
            "incomplete_reason": reason,
            "switches": [{"at": f"{a:04X}", "cases": n} for a, n in switches],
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
                **{
                    x: y
                    for x, y in v.items()
                    if x not in ("callees", "tail_jumps")
                },
                "callees": [f"{s:04X}:{o:04X}" for s, o in v["callees"]],
                "tail_jumps": [f"{t:04X}" for t in v["tail_jumps"]],
                "leaf": k in set(leaves),
            }
            for k, v in sorted(graph.items(), key=lambda kv: -kv[1]["calls"])
        ],
    }
    # The object-behaviour dispatch table, reached by `lcall es:[bx + 0x16d1]`
    # after loading segment 0x4CA5. Objects hold a handler index at offset
    # 0x0A; zero means no handler, which is why entry zero is null.
    relocated = relocated_addresses()
    dispatch = read_dispatch_table(image, 0x4CA5, 0x16D1, image_segment, relocated)
    called = {f"{s:04X}:{o:04X}" for s, o in known}
    payload["dispatch_table"] = {
        "reached_by": "lcall es:[bx + 0x16d1] with es = 0x4CA5 + load segment",
        "index_field": "offset 0x0A of the object, zero meaning no handler",
        "entry_bytes": 4,
        "entries": len(dispatch),
        "handlers": [
            {
                "index": i,
                "target": f"{s:04X}:{o:04X}",
                "observed": f"{s:04X}:{o:04X}" in called,
            }
            for i, (s, o) in enumerate(dispatch)
        ],
    }

    with open(OUT, "w") as f:
        json.dump(payload, f, indent=1)

    total = len(graph)
    clean = sum(1 for v in graph.values() if v["walked_cleanly"])
    print(f"{total} functions the game called; {clean} walked cleanly to a return")
    print(f"{len(leaves)} are leaves (call nothing, so portable on their own)")
    observed_handlers = sum(
        1 for h in payload["dispatch_table"]["handlers"][1:] if h["observed"]
    )
    print(
        f"dispatch table: {len(dispatch) - 1} handlers, "
        f"{observed_handlers} of them called during the session"
    )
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
