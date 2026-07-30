#!/usr/bin/env python3
"""Check each port's declared result against what its callers actually read.

A port declares what the caller may rely on, and the shadow-differential check
compares only that. Declaring too little is therefore not a harmless omission:
it narrows the comparison until a wrong port passes. That is not hypothetical
-- the pointer comparison at 0x3F45 was declared as returning the zero flag,
matched the original on every call, and still killed the program, because four
of its fifteen callers branch on carry.

So the declaration is checked against the binary. Where the instruction after a
call site is a conditional jump, the flags that jump reads must be covered by
what the port declares it produces.

    tools/check_flags.py
"""
import re
import struct
import sys

import capstone

sys.path.insert(0, "tools")
from disasm import load_image, IMAGE_SEGMENT

# Which flags each conditional jump consults.
JUMP_FLAGS = {
    "je": {"zero"}, "jz": {"zero"}, "jne": {"zero"}, "jnz": {"zero"},
    "jb": {"carry"}, "jc": {"carry"}, "jnae": {"carry"},
    "jae": {"carry"}, "jnc": {"carry"}, "jnb": {"carry"},
    "ja": {"carry", "zero"}, "jnbe": {"carry", "zero"},
    "jbe": {"carry", "zero"}, "jna": {"carry", "zero"},
    "js": {"sign"}, "jns": {"sign"},
    "jl": {"sign", "overflow"}, "jge": {"sign", "overflow"},
    "jle": {"sign", "overflow", "zero"}, "jg": {"sign", "overflow", "zero"},
    "jo": {"overflow"}, "jno": {"overflow"},
    "jp": {"parity"}, "jnp": {"parity"},
}

# What each declared result covers.
PROVIDES = {
    "Word": set(), "Long": set(), "Regs": set(),
    "Carry": {"carry"}, "Zero": {"zero"}, "Ordering": {"carry", "zero"},
    "CarryAndRegs": {"carry"},
}


def ports():
    text = open("crates/dos/src/shims/table.rs").read()
    for block in re.findall(r"PortedFunction \{(.*?)\n    \}", text, re.S):
        name = re.search(r'name: "([^"]+)"', block)
        offset = re.search(r"image_offset: (0x[0-9A-Fa-f_]+)", block)
        returns = re.search(r"returns: Returns::(\w+)", block)
        far = re.search(r"far: (\w+)", block)
        if name and offset and returns:
            yield (name.group(1), int(offset.group(1).replace("_", ""), 0),
                   returns.group(1), far.group(1) == "true")


def call_sites(image, target, far):
    """Every place the binary calls `target`."""
    sites = []
    for at in range(len(image) - 5):
        if far and image[at] == 0x9A:
            off, seg = struct.unpack_from("<HH", image, at + 1)
            if seg >= IMAGE_SEGMENT and ((seg - IMAGE_SEGMENT) << 4) + off == target:
                sites.append((at, 5))
        elif not far and image[at] == 0xE8:
            rel = struct.unpack_from("<h", image, at + 1)[0]
            # A near call stays inside its own segment, so the target shares the
            # segment base with the call site; the difference is what matters.
            if at + 3 + rel == target:
                sites.append((at, 3))
    return sites


def main():
    image = load_image()
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
    problems = 0

    for name, offset, returns, far in ports():
        provided = PROVIDES.get(returns, set())
        needed = {}
        for at, length in call_sites(image, offset, far):
            after = at + length
            instruction = next(md.disasm(bytes(image[after:after + 8]), after), None)
            if instruction and instruction.mnemonic in JUMP_FLAGS:
                for flag in JUMP_FLAGS[instruction.mnemonic]:
                    needed.setdefault(flag, []).append((at, instruction.mnemonic))

        direct = len(call_sites(image, offset, far))
        missing = set(needed) - provided
        sites = sum(len(v) for v in needed.values())
        if missing:
            problems += 1
            print(f"  {name:<24} declares {returns:<9} but callers read "
                  f"{', '.join(sorted(missing))}")
            for flag in sorted(missing):
                for at, mnemonic in needed[flag][:3]:
                    print(f"      {at:#07x}: {mnemonic}")
        else:
            if sites:
                covered = f"covers {sites} flag-reading call site(s)"
            elif direct:
                covered = f"no caller branches on flags ({direct} call site(s) checked)"
            else:
                # Reached only through a pointer table, so there is no call site
                # to read. Saying "ok" here would be claiming a check that never
                # ran; the shadow-differential comparison is the only cover.
                covered = "UNCHECKED -- no direct call site; reached through a pointer table"
            print(f"  {name:<24} {returns:<9} ok -- {covered}")

    if problems:
        print(f"\n{problems} port(s) declare less than their callers rely on")
        return 1
    print("\nevery port declares at least what its callers read")
    return 0


sys.exit(main())
