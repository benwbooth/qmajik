#!/usr/bin/env python3
"""Differential oracle for remove_status_child (`041d:2a22` = 0x6BF2):

Synthesizes an actor whose effect list holds a status child chained
(+0x0c & 1) to a kind-0x49 companion carrying descriptor 0x9c (the REAL
'freaked out' descriptor from the load image: flags 0x5440 -> clears actor
+0x2d mask 0x10, prints the wear-off message), runs the ORIGINAL routine, and
checks: the flag-clear on the current actor, the monster no-clear quirk, and
the return value — the exact semantics the runtime's
fire_status_removal_event wires.
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

ACTOR  = 0x62000
CHILD  = 0x62100
COMP   = 0x62180   # the kind-0x49 companion
DISPLAY = 0x64000  # tile display array [0x13b] scratch (100*0x64 bytes)

# Stub the presentation/free calls the routine makes.
STUBS = [
    (0x1bbc, 0x1498),  # string copy
    (0x1bbc, 0x14ca),  # string append
    (0x074e, 0x030b),  # print
    (0x074e, 0x061e),  # error print
    (0x337f, 0x0767),  # free record chain
    (0x3874, 0x000a),  # current-actor refresh
    (0x3fde, 0x000f),  # timer service
]

def build(orc, current_is_source):
    orc.reset()
    for seg, off in STUBS:
        orc.stub_far(seg, off, lambda o: None)
    orc.zero(ACTOR, 0x40); orc.zero(CHILD, 0x40); orc.zero(COMP, 0x40)
    orc.zero(DISPLAY, 100 * 0x64)
    # display array far ptr [4057:0x13b]
    orc.w16(0x40570 + 0x13b, 0x0000)
    orc.w16(0x40570 + 0x13d, DISPLAY >> 4)
    # actor-list head [4057:0x13f] = null (0x200 walk no-ops)
    orc.w16(0x40570 + 0x13f, 0); orc.w16(0x40570 + 0x141, 0)
    # actor: +0x2d carries the hallucination bit 0x10; effect head +0x8 -> child
    orc.w8(ACTOR + 0x2d, 0x10)
    orc.w16(ACTOR + 0x8, CHILD & 0xF); orc.w16(ACTOR + 0xa, CHILD >> 4)
    # child: kind 0x96 (the freaked-out status child), continuation flag,
    # next -> companion
    orc.w16(CHILD + 0x8, 0x96)
    orc.w16(CHILD + 0xc, 0x1)
    orc.w16(CHILD + 0x0, COMP & 0xF); orc.w16(CHILD + 0x2, COMP >> 4)
    # companion: kind 0x49, descriptor index 0x9c
    orc.w16(COMP + 0x8, 0x49)
    orc.w16(COMP + 0x12, 0x9c)
    # current actor globals
    if current_is_source:
        orc.w16(0x40570 + 0x143, ACTOR & 0xF); orc.w16(0x40570 + 0x145, ACTOR >> 4)
    else:
        orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)

def call_checked(orc, label):
    try:
        return orc.call_far(0x6BF2, [ACTOR & 0xF, ACTOR >> 4, CHILD & 0xF, CHILD >> 4])
    except Exception as exc:
        from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP
        cs = orc.uc.reg_read(UC_X86_REG_CS); ip = orc.uc.reg_read(UC_X86_REG_IP)
        print(f"{label}: exception at {cs:#x}:{ip:#x} (flat {cs*16+ip:#x}): {exc}")
        raise

def main():
    orc = Oracle()
    failures = 0

    # 1) current actor: the 0x9c descriptor's 0x4000 flag clears +0x2d mask 0x10.
    build(orc, True)
    ax, _ = call_checked(orc, 'case1')
    flags = orc.r8(ACTOR + 0x2d)
    # The full removal path has no meaningful return value (AX is leftover);
    # the observable contract is the flag clear.
    if flags & 0x10 != 0:
        print(f"REMOVAL current-actor MISMATCH flags={flags:#x}"); failures += 1

    # 2) NON-current actor: the whole chain walk is skipped — bits stay set
    #    (the original quirk the runtime preserves).
    build(orc, False)
    ax, _ = orc.call_far(0x6BF2, [ACTOR & 0xF, ACTOR >> 4, CHILD & 0xF, CHILD >> 4])
    flags = orc.r8(ACTOR + 0x2d)
    if not (ax == 0 and flags & 0x10 == 0x10):
        print(f"REMOVAL monster-quirk MISMATCH ax={ax} flags={flags:#x}"); failures += 1

    # 3) inactive source returns 1 untouched.
    build(orc, True)
    orc.w8(ACTOR + 0x2d, 0x90)  # inactive | hallucination
    ax, _ = orc.call_far(0x6BF2, [ACTOR & 0xF, ACTOR >> 4, CHILD & 0xF, CHILD >> 4])
    flags = orc.r8(ACTOR + 0x2d)
    if not (ax == 1 and flags == 0x90):
        print(f"REMOVAL inactive MISMATCH ax={ax} flags={flags:#x}"); failures += 1

    # 4) sentinel child returns 1 untouched.
    build(orc, True)
    orc.w16(CHILD + 0xc, 0x80)
    ax, _ = orc.call_far(0x6BF2, [ACTOR & 0xF, ACTOR >> 4, CHILD & 0xF, CHILD >> 4])
    flags = orc.r8(ACTOR + 0x2d)
    if not (ax == 1 and flags == 0x10):
        print(f"REMOVAL sentinel MISMATCH ax={ax} flags={flags:#x}"); failures += 1

    print(f"remove_status_child (041d:2a22): {'OK' if failures == 0 else 'MISMATCHES'} (4 scenarios)")
    return 0 if failures == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
