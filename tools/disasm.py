#!/usr/bin/env python3
"""Disassemble one function out of the loaded image, by image offset.

The call graph knows where every function starts and how long it is; this
prints the instructions so a port can be written against them. Addresses are
image offsets, matching the annotations ports carry.

    tools/disasm.py 0x9854 [0x411d ...]
"""
import json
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
        at = offset
        for instruction in md.disasm(bytes(image[offset:offset + count * 8 + 16]), entry):
            print(f"  {at:05X}  {instruction.mnemonic:<7} {instruction.op_str}")
            at += instruction.size
            count -= 1
            if count == 0:
                break


main()
