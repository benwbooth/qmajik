#!/usr/bin/env python3
"""Build a call graph of MAJIK.EXE by static analysis.

Discovery starts where the program does and follows control flow outwards:
direct calls, tail calls, and the case tables of switch statements. Nothing
here depends on having run the game, so the result covers code no particular
session happens to reach.

Recursive descent alone would miss anything only ever called through a pointer,
and this program keeps its object behaviour in exactly such a table. Those are
recovered from the relocation table instead: DOS patches the segment half of
every far pointer stored in the image, so a run of relocations four bytes apart
is a table of far function pointers, and its length is bounded exactly rather
than guessed. Each candidate target still has to decode as code before it is
believed.

Functions are keyed by their offset within the load image, so the same code
reached through different segment values is one function rather than several.

    nix develop -c python3 tools/callgraph.py [--check-against-session]
"""
import json
import os
import sys
from collections import defaultdict

from capstone import CS_ARCH_X86, CS_MODE_16, Cs

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, "original/game/qmajik/MAJIK.EXE")
SESSION = os.path.join(ROOT, "analysis/entrypoints.json")
OUT = os.path.join(ROOT, "analysis/callgraph.json")

# Where the program is loaded. Only the difference from a far pointer's
# unrelocated segment matters, so any consistent value works; this matches the
# emulator so addresses can be compared against a running machine.
IMAGE_SEGMENT = 0x0820

# A switch's jump is five bytes, so a table displacement exactly that far past
# the jump means the compiler placed it inline.
SWITCH_TABLE_AFTER_JUMP = 5
MAX_SWITCH_CASES = 256
# Past this a walk is no longer inside one function.
MAX_INSTRUCTIONS = 20000
# A run of pointers shorter than this is more likely coincidence than a table.
MIN_POINTER_TABLE = 4

RETURNS = {"ret", "retf", "iret"}
CALLS = {"call", "lcall"}
UNCONDITIONAL = {"jmp", "ljmp"}


class Program:
    def __init__(self):
        with open(EXE, "rb") as f:
            data = f.read()
        self.image = data[int.from_bytes(data[8:10], "little") * 16 :]
        self.entry_ip = int.from_bytes(data[0x14:0x16], "little")
        self.entry_cs = int.from_bytes(data[0x16:0x18], "little")
        count = int.from_bytes(data[6:8], "little")
        table = int.from_bytes(data[0x18:0x1A], "little")
        self.relocations = set()
        for i in range(count):
            at = table + 4 * i
            offset = int.from_bytes(data[at : at + 2], "little")
            segment = int.from_bytes(data[at + 2 : at + 4], "little")
            self.relocations.add((segment << 4) + offset)
        self.md = Cs(CS_ARCH_X86, CS_MODE_16)

    def word(self, at):
        return int.from_bytes(self.image[at : at + 2], "little")

    def decodes_as_code(self, image_offset, instructions=4):
        """Whether a run of valid instructions starts here."""
        if image_offset < 0 or image_offset + 16 > len(self.image):
            return False
        window = self.image[image_offset : image_offset + 40]
        decoded = list(self.md.disasm(window, 0, count=instructions))
        if len(decoded) < instructions:
            return False
        # Runs of zero bytes decode happily as `add [bx+si], al`, so a target
        # made of them is data that merely happens to be decodable.
        return any(b != 0 for b in self.image[image_offset : image_offset + 8])


def far_immediate(insn):
    """A far jump or call naming its target, as (segment, offset).

    Capstone separates the two with a comma for lcall and a colon for ljmp.
    The segment in the file is unrelocated, so the load segment is added back.
    """
    op = insn.op_str.strip()
    if "[" in op:
        return None
    for separator in (",", ":"):
        if separator in op:
            left, right = op.split(separator, 1)
            try:
                return (int(left.strip(), 0) + IMAGE_SEGMENT, int(right.strip(), 0))
            except ValueError:
                return None
    return None


def near_target(insn):
    op = insn.op_str.strip()
    if op.startswith("0x"):
        try:
            return int(op, 16)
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


def switch_targets(program, base, insn, at, bound):
    """The cases an indexed jump can reach, or an empty list if unsure."""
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
        if entry < 0 or entry + 2 > len(program.image):
            return []
        cases.append(program.word(entry))

    if inline:
        # With the table inline, every case must land past it -- that is where
        # the bodies go.
        table_end = displacement + 2 * (bound + 1)
        if any(c < table_end for c in cases):
            return []
    elif not all(program.decodes_as_code(base + c) for c in cases):
        # Without that signature nothing confirms the bounds check belonged to
        # this jump, so every case has to look like code. Guessing would invent
        # edges that do not exist.
        return []
    return cases


def walk(program, segment, offset):
    """Follow one function, returning what it reaches and how it ended."""
    base = (segment - IMAGE_SEGMENT) << 4
    seen = set()
    pending = [offset]
    calls = set()
    indirect = []
    tail_calls = set()
    switches = []
    count = 0
    complete = True
    reason = None
    last_bound = None

    while pending:
        at = pending.pop()
        while True:
            if at in seen:
                break
            seen.add(at)
            addr = base + at
            if addr < 0 or addr >= len(program.image):
                complete = False
                reason = reason or f"ran past the image at {at:04X}"
                break
            decoded = list(
                program.md.disasm(program.image[addr : addr + 16], at, count=1)
            )
            if not decoded:
                complete = False
                reason = reason or f"undecodable bytes at {at:04X}"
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
                if mnemonic == "lcall":
                    target = far_immediate(insn)
                else:
                    near = near_target(insn)
                    target = (segment, near) if near is not None else None
                if target is not None:
                    calls.add(target)
                else:
                    indirect.append(f"{at:04X} {mnemonic} {insn.op_str}")
                at += insn.size
                continue

            if mnemonic in UNCONDITIONAL:
                if mnemonic == "ljmp":
                    far = far_immediate(insn)
                    if far is not None:
                        tail_calls.add(far)
                        break
                target = near_target(insn)
                if target is None:
                    cases = switch_targets(program, base, insn, at, last_bound)
                    if cases:
                        switches.append((at, len(cases)))
                        pending.extend(cases)
                        break
                    complete = False
                    reason = (
                        reason or f"computed jump at {at:04X}: {mnemonic} {insn.op_str}"
                    )
                    break
                at = target
                continue

            if mnemonic.startswith("j") or mnemonic.startswith("loop"):
                target = near_target(insn)
                if target is not None:
                    pending.append(target)
                at += insn.size
                continue

            at += insn.size

    return {
        "calls": calls,
        "indirect": indirect,
        "tail_calls": tail_calls,
        "switches": switches,
        "instructions": count,
        "complete": complete,
        "reason": reason,
    }


def pointer_tables(program):
    """Runs of far pointers stored in the image, found via relocations.

    DOS patches the segment word of every far pointer, so consecutive
    relocations four bytes apart are an array of them. This is what recovers
    functions only ever reached through a pointer.
    """
    addresses = sorted(program.relocations)
    runs = []
    run = []
    for at in addresses:
        if run and at - run[-1] == 4:
            run.append(at)
            continue
        if len(run) >= MIN_POINTER_TABLE:
            runs.append(run)
        run = [at]
    if len(run) >= MIN_POINTER_TABLE:
        runs.append(run)

    tables = []
    for run in runs:
        entries = []
        for segment_word_at in run:
            # The relocation points at the segment half; the offset precedes it.
            entry = segment_word_at - 2
            entries.append(
                (program.word(entry + 2) + IMAGE_SEGMENT, program.word(entry))
            )
        tables.append({"at": run[0] - 2, "count": len(entries), "entries": entries})
    return tables


def main():
    program = Program()
    image_len = len(program.image)

    def image_offset(segment, offset):
        return ((segment - IMAGE_SEGMENT) << 4) + offset

    entry = (program.entry_cs + IMAGE_SEGMENT, program.entry_ip)
    roots = {image_offset(*entry): (entry, "program entry point")}

    tables = pointer_tables(program)
    code_pointers = 0
    for table in tables:
        for segment, offset in table["entries"]:
            at = image_offset(segment, offset)
            if 0 <= at < image_len and program.decodes_as_code(at):
                code_pointers += 1
                roots.setdefault(at, ((segment, offset), "pointer table"))

    print(f"entry point {entry[0]:04X}:{entry[1]:04X}")
    print(
        f"{len(tables)} far-pointer tables via relocations; "
        f"{code_pointers} of their entries decode as code"
    )

    functions = {}
    origin = {at: why for at, (_, why) in roots.items()}
    queue = [(at, target) for at, (target, _) in roots.items()]
    while queue:
        at, (segment, offset) = queue.pop()
        if at in functions or not (0 <= at < image_len):
            continue
        functions[at] = {
            "segment": segment,
            "offset": offset,
            **walk(program, segment, offset),
        }
        for target in functions[at]["calls"] | functions[at]["tail_calls"]:
            target_at = image_offset(*target)
            if target_at not in functions and 0 <= target_at < image_len:
                origin.setdefault(target_at, "called")
                queue.append((target_at, target))

    callers = defaultdict(set)
    for at, f in functions.items():
        for target in f["calls"] | f["tail_calls"]:
            callers[image_offset(*target)].add(at)

    leaves = {
        at
        for at, f in functions.items()
        if not f["calls"] and not f["tail_calls"] and not f["indirect"] and f["complete"]
    }

    payload = {
        "image_segment": IMAGE_SEGMENT,
        "entry_point": f"{entry[0]:04X}:{entry[1]:04X}",
        "discovered": len(functions),
        "functions": [
            {
                "entry": f"{f['segment']:04X}:{f['offset']:04X}",
                "image_offset": at,
                "instructions": f["instructions"],
                "callers": len(callers.get(at, ())),
                "callees": sorted(
                    f"{s:04X}:{o:04X}" for s, o in f["calls"] | f["tail_calls"]
                ),
                "indirect_sites": f["indirect"],
                "switches": [{"at": f"{a:04X}", "cases": n} for a, n in f["switches"]],
                "walked_cleanly": f["complete"],
                "incomplete_reason": f["reason"],
                "found_by": origin.get(at, "called"),
                "leaf": at in leaves,
            }
            for at, f in sorted(functions.items())
        ],
        "pointer_tables": [
            {
                "at": t["at"],
                "count": t["count"],
                "entries": [f"{s:04X}:{o:04X}" for s, o in t["entries"]],
            }
            for t in tables
        ],
    }
    with open(OUT, "w") as f:
        json.dump(payload, f, indent=1)

    clean = sum(1 for f in functions.values() if f["complete"])
    indirect = sum(1 for f in functions.values() if f["indirect"])
    from_tables = sum(1 for at in functions if origin.get(at) == "pointer table")
    print(f"{len(functions)} functions discovered; {clean} walked cleanly")
    print(f"{len(leaves)} leaves; {indirect} make indirect calls")
    print(f"{from_tables} were reachable only through a pointer table")
    print(f"wrote {OUT}")

    if "--check-against-session" in sys.argv and os.path.exists(SESSION):
        with open(SESSION) as f:
            observed = json.load(f)
        seen = observed["entry_points"]
        missing = [e for e in seen if e["image_offset"] not in functions]
        print(
            f"\ncross-check against a recorded session: {len(seen)} entry points were "
            f"actually called, of which static analysis missed {len(missing)}"
        )
        for e in sorted(missing, key=lambda x: -x["calls"])[:10]:
            print(f"  {e['segment']:04X}:{e['offset']:04X} called {e['calls']}x")

    print("\nsmallest leaves -- the easiest first ports:")
    print(f"{'entry':>11} {'callers':>8} {'insns':>6}  image offset")
    for at in sorted(leaves, key=lambda a: functions[a]["instructions"])[:20]:
        f = functions[at]
        print(
            f"  {f['segment']:04X}:{f['offset']:04X} {len(callers.get(at, ())):>8} "
            f"{f['instructions']:>6}  {at:#07x}"
        )


if __name__ == "__main__":
    main()
