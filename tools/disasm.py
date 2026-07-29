#!/usr/bin/env python3
"""Disassemble one function out of the loaded image, by image offset.

The call graph knows where every function starts and how long it is; this
prints the instructions so a port can be written against them. Addresses are
image offsets, matching the annotations ports carry.

    tools/disasm.py 0x9854 [0x411d ...]
"""
import json
import re
import struct
import sys

import capstone

IMAGE_SEGMENT = 0x0810


def load_image():
    exe = open("original/game/qmajik/MAJIK.EXE", "rb").read()
    header_paragraphs = struct.unpack_from("<H", exe, 8)[0]
    start = header_paragraphs * 16
    # e_cblp (bytes used on the last page) comes before e_cp (page count).
    last_page, pages = struct.unpack_from("<HH", exe, 2)
    end = pages * 512 - (512 - last_page if last_page else 0)
    image = bytearray(exe[start:end])
    # Relocations, so far pointers read as the loaded program sees them.
    count, table = struct.unpack_from("<HH", exe, 6)[0], struct.unpack_from("<H", exe, 0x18)[0]
    for i in range(count):
        off, seg = struct.unpack_from("<HH", exe, table + i * 4)
        at = (seg << 4) + off
        if at + 2 <= len(image):
            patched = (struct.unpack_from("<H", image, at)[0] + IMAGE_SEGMENT) & 0xFFFF
            struct.pack_into("<H", image, at, patched)
    return image


JUMP_TABLE = re.compile(r"word ptr cs:\[[a-z]{2} \+ (0x[0-9a-f]+)\]")
BOUND = re.compile(r"^(?:ax|bx|cx|dx), (0x[0-9a-f]+|\d+)$")
BRANCH = re.compile(r"^(0x[0-9a-f]+)$")


def main():
    image = load_image()
    graph = {f["image_offset"]: f for f in json.load(open("analysis/callgraph.json"))["functions"]}
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)

    for argument in sys.argv[1:]:
        offset = int(argument, 0)
        function = graph.get(offset)
        if function is None:
            print(f"{offset:#07x}: not a known function")
            continue
        segment, entry = (int(part, 16) for part in function["entry"].split(":"))
        count = function["instructions"]
        print(f"\n=== {offset:#07x}  ({function['entry']}, {count} instructions, "
              f"{function['callers']} callers, leaf={function['leaf']}) ===")

        # Segment-relative addresses are what the listing shows; this is what
        # turns one into a load-image offset.
        base = offset - entry
        at, ip = offset, entry
        # The last bound compared against before an indirect jump, which is how
        # many entries its table has minus one.
        bound = None
        while count > 0:
            stepped = False
            for instruction in md.disasm(bytes(image[at:at + count * 8 + 16]), ip):
                text = f"  {at:05X}  {instruction.mnemonic:<7} {instruction.op_str}"
                # Resolve a branch to where it actually lands, so a listing can
                # be read without doing the arithmetic by hand every time.
                target = BRANCH.match(instruction.op_str)
                if target and instruction.mnemonic[0] in "jl" and "," not in instruction.op_str:
                    text += f"    -> {base + int(target.group(1), 0):05X}"
                print(text)
                if instruction.mnemonic == "cmp":
                    held = BOUND.match(instruction.op_str)
                    bound = int(held.group(1), 0) if held else bound
                at += instruction.size
                ip += instruction.size
                count -= 1
                stepped = True

                # An indirect jump through a table: what follows is data, not
                # code. Disassembling it produces convincing nonsense and
                # everything after it is misaligned, which is the whole reason
                # this is here.
                table = JUMP_TABLE.search(instruction.op_str)
                if table and bound is not None:
                    start = base + int(table.group(1), 0)
                    entries = bound + 1
                    print(f"  {start:05X}  <jump table, {entries} entries>")
                    for i in range(entries):
                        word = int.from_bytes(image[start + 2 * i:start + 2 * i + 2], "little")
                        print(f"           [{i:>2}] -> {base + word:05X}")
                    # Carry on after it, wherever that lands.
                    skip = (start + 2 * entries) - at
                    at += skip
                    ip += skip
                    bound = None
                    break
            if not stepped:
                break


main()
