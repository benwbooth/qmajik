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
# unrelocated segment matters for the analysis itself, but it must match what
# the emulator uses or the two disagree about every address they print --
# which is exactly the confusion this constant existing separately caused.
IMAGE_SEGMENT = 0x0810

# A switch's jump is five bytes, so a table displacement exactly that far past
# the jump means the compiler placed it inline.
SWITCH_TABLE_AFTER_JUMP = 5
MAX_SWITCH_CASES = 256
# Past this a walk is no longer inside one function.
MAX_INSTRUCTIONS = 20000
# A run of pointers shorter than this is more likely coincidence than a table.
MIN_POINTER_TABLE = 4
# Near-pointer tables have no relocation to confirm them, so they need a longer
# run before they are believable.
MIN_NEAR_POINTER_TABLE = 6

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

    def looks_like_text(self, image_offset, run=6):
        """Whether this address holds printable text rather than code.

        Far pointers to string literals are relocated exactly like far pointers
        to functions, so a table of them is indistinguishable from a dispatch
        table until the targets are examined.
        """
        window = self.image[image_offset : image_offset + run]
        if len(window) < run:
            return False
        return all(0x20 <= b <= 0x7E or b in (9, 10, 13) for b in window)

    def has_function_prologue(self, image_offset):
        """Whether this looks like the start of a compiled function.

        Turbo C opens a function by setting up a frame, and 88% of the
        functions reached here by direct call -- which are certainly code --
        begin with exactly these two bytes.
        """
        return self.image[image_offset : image_offset + 2] == b"\x55\x8b"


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
    """A branch or call target given as a plain address.

    Small targets are rendered without an 0x prefix, so requiring one silently
    turned `call 3` into an unresolved indirect call. Anything with brackets or
    a register name simply fails to parse, which is the wanted answer.
    """
    op = insn.op_str.strip()
    try:
        return int(op, 0)
    except ValueError:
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


def near_pointer_tables(program, segment, image_len, known_offsets):
    """Find arrays of near pointers to code within one segment.

    A near pointer holds no segment, so DOS never relocates it and the
    relocation table cannot reveal these the way it reveals far ones. They have
    to be recognised by what they point at: a run of consecutive words that all
    address code in this same segment is a vector table, and this program uses
    one to dispatch into its graphics driver.

    The run has to be long, and most of its targets have to begin with a real
    function prologue, or ordinary data would qualify by accident.
    """
    base = (segment - IMAGE_SEGMENT) << 4
    limit = min(0x10000, image_len - base)
    if limit <= 0:
        return []

    def plausible(word):
        at = base + word
        if not (0 <= at < image_len) or word == 0:
            return False
        return program.decodes_as_code(at) and not program.looks_like_text(at)

    tables = []
    at = 0
    while at + 2 <= limit:
        word = program.word(base + at)
        if not plausible(word):
            at += 2
            continue
        run = []
        scan = at
        while scan + 2 <= limit:
            candidate = program.word(base + scan)
            if not plausible(candidate):
                break
            run.append(candidate)
            scan += 2
        if len(run) >= MIN_NEAR_POINTER_TABLE:
            with_prologue = sum(1 for w in run if program.has_function_prologue(base + w))
            if with_prologue * 2 >= len(run):
                tables.append((at, run))
        at = max(scan, at + 2)
    return tables


# Registers a straight-line evaluation tracks. Anything outside this set makes
# the value unknown rather than guessed at.
WORD_REGISTERS = {"ax", "bx", "cx", "dx", "si", "di", "bp"}
SEGMENT_REGISTERS = {"es", "ds", "ss"}
# Byte registers matter because a shift count arrives in cl.
BYTE_REGISTERS = {"al": "ax", "ah": "ax", "bl": "bx", "bh": "bx",
                  "cl": "cx", "ch": "cx", "dl": "dx", "dh": "dx"}


def evaluate_block(program, segment, start, budget=512, until=None):
    """Interpret straight-line code, returning stores whose value is known.

    Some function pointers are not stored as constants but computed, and this
    program computes one that way to reach its graphics driver. Every input to
    that computation is static -- immediates, and words read out of initialised
    data -- so following the arithmetic resolves it exactly, which reading
    stored pointers alone never could.

    Values are kept as they will be at run time: an immediate or a data word
    that DOS relocates has the load segment added, so segments compare directly
    with anything the emulator reports. Any instruction outside the handled set
    discards whatever it writes, so an unresolved value is dropped rather than
    guessed.
    """
    base = (segment - IMAGE_SEGMENT) << 4
    known = {}
    stores = {}
    at = start
    stop = start + budget

    def forget(name):
        """Drop a register and anything that overlaps it.

        Byte registers are halves of word ones, so writing either makes the
        other's tracked value stale.
        """
        known.pop(name, None)
        if name in BYTE_REGISTERS:
            known.pop(BYTE_REGISTERS[name], None)
        else:
            for byte, word in BYTE_REGISTERS.items():
                if word == name:
                    known.pop(byte, None)

    def value_of(text):
        text = text.strip()
        if text in known:
            return known[text]
        try:
            return int(text, 0)
        except ValueError:
            return None

    while at < stop:
        addr = base + at
        decoded = list(program.md.disasm(program.image[addr : addr + 16], at, count=1))
        if not decoded:
            break
        insn = decoded[0]
        if until is not None and insn.address == until:
            break
        at += insn.size
        mnemonic, operands = insn.mnemonic, insn.op_str

        if mnemonic in ("ret", "retf", "iret"):
            break

        if "," not in operands:
            # Anything that is not a two-operand move or arithmetic may have
            # side effects this does not model.
            if mnemonic in ("ret", "retf", "iret"):
                break
            if mnemonic in ("push", "pop", "nop"):
                continue
            known.clear()
            continue

        left, right = (part.strip() for part in operands.split(",", 1))

        if mnemonic == "mov":
            # A store to a fixed address, which is what this is looking for.
            if left.startswith("word ptr [") and right in known:
                try:
                    where = int(left[len("word ptr [") : -1], 0)
                    stores[where] = known[right]
                except ValueError:
                    pass
                continue
            # A load from initialised data, possibly through a segment register.
            if right.startswith("word ptr "):
                body = right[len("word ptr ") :]
                data_segment = segment
                if ":" in body:
                    sreg, body = body.split(":", 1)
                    if sreg not in known:
                        known.pop(left, None)
                        continue
                    data_segment = known[sreg]
                try:
                    offset = int(body.strip("[]"), 0)
                except ValueError:
                    known.pop(left, None)
                    continue
                source = ((data_segment - IMAGE_SEGMENT) << 4) + offset
                if not (0 <= source + 1 < len(program.image)):
                    forget(left)
                    continue
                word = program.word(source)
                # A relocated data word holds a segment, so it gains the load
                # address at run time just as an immediate would.
                if source in program.relocations:
                    word = (word + IMAGE_SEGMENT) & 0xFFFF
                forget(left)
                known[left] = word
                continue
            if left in WORD_REGISTERS | SEGMENT_REGISTERS | set(BYTE_REGISTERS):
                source = value_of(right)
                if source is None:
                    forget(left)
                    continue
                # An immediate DOS patches is a segment value.
                if any(
                    (insn.address + k + base) in program.relocations
                    for k in range(insn.size)
                ):
                    source = (source + IMAGE_SEGMENT) & 0xFFFF
                forget(left)
                known[left] = source
                continue
            forget(left)
            continue

        if left not in WORD_REGISTERS or (left not in known and mnemonic != "xor"):
            forget(left)
            continue

        if mnemonic == "xor" and left == right:
            known[left] = 0
            continue
        operand = value_of(right)
        if operand is None:
            forget(left)
            continue
        if mnemonic == "add":
            known[left] = (known[left] + operand) & 0xFFFF
        elif mnemonic == "sub":
            known[left] = (known[left] - operand) & 0xFFFF
        elif mnemonic == "shr":
            known[left] = (known[left] >> (operand & 0x1F)) & 0xFFFF
        elif mnemonic == "shl":
            known[left] = (known[left] << (operand & 0x1F)) & 0xFFFF
        else:
            forget(left)

    return stores, known


def resolve_global_pointer(program, address):
    """Targets a `lcall [address]` can reach, by finding what stores there.

    A call through a global function pointer is only opaque until you ask what
    writes the pointer. Turbo C initialises these with immediate stores, so the
    offset and the segment can both be recovered -- and the segment half is
    relocated, which confirms it really is a far pointer rather than a
    coincidence.
    """
    # mov word ptr [addr], imm16
    def stores(at):
        pattern = bytes([0xC7, 0x06, at & 0xFF, at >> 8])
        found = []
        start = 0
        while True:
            i = program.image.find(pattern, start)
            if i < 0:
                return found
            found.append(i)
            start = i + 1

    offsets = {program.word(i + 4) for i in stores(address)}
    segments = set()
    dynamic = False
    for i in stores(address + 2):
        # The stored segment must be relocated, or this is not a far pointer.
        if (i + 4) in program.relocations:
            segments.add(program.word(i + 4) + IMAGE_SEGMENT)
        else:
            dynamic = True
    if not offsets or not segments:
        return [], True
    return [(s, o) for s in segments for o in offsets], dynamic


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

    # Pointer-table entries need real scrutiny: a table of far pointers to
    # string literals is indistinguishable from a dispatch table until the
    # targets themselves are examined. Decoding is far too weak a test on its
    # own, since ASCII and runs of zeroes both disassemble happily.
    tables = pointer_tables(program)
    considered = accepted = rejected_text = rejected_walk = 0
    for table in tables:
        for segment, offset in table["entries"]:
            at = image_offset(segment, offset)
            if not (0 <= at < image_len) or not program.decodes_as_code(at):
                continue
            considered += 1
            if program.looks_like_text(at):
                rejected_text += 1
                continue
            # A compiled function ends at a return. Anything that instead runs
            # off into undecodable bytes was never code, so a tentative walk
            # settles it -- and the prologue alone is enough for the common
            # case.
            if not program.has_function_prologue(at):
                if not walk(program, segment, offset)["complete"]:
                    rejected_walk += 1
                    continue
            accepted += 1
            roots.setdefault(at, ((segment, offset), "pointer table"))

    print(f"entry point {entry[0]:04X}:{entry[1]:04X}")
    print(f"{len(tables)} far-pointer tables via relocations")
    print(
        f"  {considered} entries decoded; {accepted} accepted as functions, "
        f"{rejected_text} rejected as text, {rejected_walk} rejected for not "
        f"reaching a return"
    )

    # Calls through a global pointer, resolved by finding what writes it.
    resolved_globals = {}
    unresolved_globals = set()
    for table in ():
        pass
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

    # Now that the reachable code is known, resolve its calls through global
    # pointers and follow whatever they name.
    import re as _re

    pending_roots = []
    for f in functions.values():
        for site in f["indirect"]:
            match = _re.search(r"lcall \[(0x[0-9a-f]+)\]", site)
            if not match:
                continue
            address = int(match.group(1), 0)
            if address in resolved_globals or address in unresolved_globals:
                continue
            targets, dynamic = resolve_global_pointer(program, address)
            if targets:
                resolved_globals[address] = targets
                for target in targets:
                    at = image_offset(*target)
                    if 0 <= at < image_len and at not in functions:
                        origin.setdefault(at, "global pointer")
                        pending_roots.append((at, target))
            if dynamic or not targets:
                unresolved_globals.add(address)

    while pending_roots:
        at, (segment, offset) = pending_roots.pop()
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
                pending_roots.append((target_at, target))

    print(
        f"global function pointers: {len(resolved_globals)} resolved, "
        f"{len(unresolved_globals)} also written at run time"
    )

    # Some pointers are computed rather than stored as constants. Interpreting
    # the straight-line code that builds them resolves those exactly.
    computed = {}
    for f in list(functions.values()):
        for where, value in evaluate_block(program, f["segment"], f["offset"])[0].items():
            computed.setdefault(where, set()).add(value)

    computed_targets = 0
    for f in list(functions.values()):
        for site in f["indirect"]:
            match = _re.search(r"lcall \[(0x[0-9a-f]+)\]", site)
            if not match:
                continue
            address = int(match.group(1), 0)
            offsets = computed.get(address, set())
            segments = computed.get(address + 2, set())
            for seg in segments:
                for off in offsets:
                    at = image_offset(seg, off)
                    if 0 <= at < image_len and at not in functions:
                        origin.setdefault(at, "computed pointer")
                        pending_roots.append((at, (seg, off)))
                        computed_targets += 1
    print(f"computed function pointers: {computed_targets} targets resolved by evaluation")

    while pending_roots:
        at, (segment, offset) = pending_roots.pop()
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
                pending_roots.append((target_at, target))

    # Thunks that dispatch through a caller-supplied index.
    #
    # A function containing `call [reg + disp]` cannot be resolved on its own,
    # because the register is a parameter. It can be resolved from its callers:
    # each sets the register to a constant naming the slot it wants, and the
    # thunk reads that slot out of its own code segment. That needs constant
    # propagation across a call rather than within one function.
    thunk_targets = 0
    for thunk in list(functions.values()):
        inner = None
        for site in thunk["indirect"]:
            match = _re.match(r"([0-9A-F]{4}) call word ptr \[(\w+) \+ (0x[0-9a-f]+)\]", site)
            if match:
                inner = (match.group(2), int(match.group(3), 0))
                break
        if inner is None:
            continue
        register, displacement = inner

        # Which pointer variables name this thunk, so its callers can be found.
        thunk_at = image_offset(thunk["segment"], thunk["offset"])
        pointers = {
            address
            for address, targets in resolved_globals.items()
            if any(image_offset(*t) == thunk_at for t in targets)
        } | {
            address
            for address in computed
            if address + 2 in computed
            and any(
                image_offset(s2, o2) == thunk_at
                for s2 in computed[address + 2]
                for o2 in computed[address]
            )
        }
        if not pointers:
            continue

        for caller in list(functions.values()):
            for site in caller["indirect"]:
                match = _re.match(r"([0-9A-F]{4}) lcall \[(0x[0-9a-f]+)\]", site)
                if not match or int(match.group(2), 0) not in pointers:
                    continue
                site_at = int(match.group(1), 16)
                _, registers = evaluate_block(
                    program, caller["segment"], caller["offset"], budget=4096, until=site_at
                )
                if register not in registers:
                    continue
                slot = registers[register] + displacement
                # The thunk sets its data segment from its own code segment, so
                # the slot is read from there.
                source = ((thunk["segment"] - IMAGE_SEGMENT) << 4) + slot
                if not (0 <= source + 1 < image_len):
                    continue
                target = (thunk["segment"], program.word(source))
                at = image_offset(*target)
                if 0 <= at < image_len and at not in functions:
                    origin.setdefault(at, "thunk dispatch")
                    pending_roots.append((at, target))
                    thunk_targets += 1

    print(f"thunk dispatch: {thunk_targets} targets resolved across calls")

    while pending_roots:
        at, (segment, offset) = pending_roots.pop()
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
                pending_roots.append((target_at, target))

    # Vector tables of near pointers, which no relocation can point to.
    near_tables = []
    for segment in sorted({f["segment"] for f in functions.values()}):
        for at, run in near_pointer_tables(program, segment, image_len, None):
            near_tables.append((segment, at, run))
            for word in run:
                target_at = image_offset(segment, word)
                if 0 <= target_at < image_len and target_at not in functions:
                    origin.setdefault(target_at, "near pointer table")
                    pending_roots.append((target_at, (segment, word)))
    near_targets = sum(len(r) for _, _, r in near_tables)
    print(
        f"near-pointer vector tables: {len(near_tables)} found, "
        f"naming {near_targets} targets"
    )

    while pending_roots:
        at, (segment, offset) = pending_roots.pop()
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
                pending_roots.append((target_at, target))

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
        "global_pointers": {
            f"{a:#06x}": [f"{s:04X}:{o:04X}" for s, o in t]
            for a, t in sorted(resolved_globals.items())
        },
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
