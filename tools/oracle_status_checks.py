#!/usr/bin/env python3
"""Differential oracle for the status-engine core:

1. one_to (`74e:573` @ 0x7A53): raw % limit + 1 over the real rand(), with the
   ported Borland step as the expected stream.
2. The scheduled status-extension handler (`0x30101`): guards, raw 16-bit
   magnitude subtract, return value — against the runtime's
   fire_status_extension_event semantics.
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

SEED_FLAT = 0x53400

def port_rand(seed):
    seed = (seed * 0x015A4E35 + 1) & 0xFFFFFFFF
    return seed, (seed >> 16) & 0x7FFF

def check_one_to():
    orc = Oracle()
    failures = 0
    seed = 0x1234
    orc.reset()
    orc.w16(SEED_FLAT, seed & 0xFFFF)
    orc.w16(SEED_FLAT + 2, seed >> 16)
    for limit in (1, 2, 4, 6, 9, 10, 20, 50, 99, 100, 0x63, 0x31, 0):
        ax, _ = orc.call_far(0x7A53, [limit])
        if limit == 0:
            expect = 1
        else:
            seed, raw = port_rand(seed)
            expect = raw % limit + 1
        if ax != expect:
            print(f"one_to MISMATCH limit={limit}: original={ax} port={expect}")
            failures += 1
    print(f"one_to (74e:573): {'OK' if failures == 0 else 'MISMATCHES'} (13 limits, live rand stream)")
    return failures

ACTOR = 0x62000
CHILD = 0x62100

def check_extension_handler():
    orc = Oracle()
    failures = 0
    def setup(flags2d, child_c, magnitude):
        orc.reset()
        orc.zero(ACTOR, 0x40)
        orc.zero(CHILD, 0x20)
        orc.w8(ACTOR + 0x2d, flags2d)
        orc.w16(CHILD + 0xc, child_c)
        orc.w16(CHILD + 0x12, magnitude)
        # current-actor globals: someone else, so no message path
        orc.w16(0x40570 + 0x143, 0x0000)
        orc.w16(0x40570 + 0x145, 0x0000)
    def call(decrement):
        # args: (source_off, source_seg, child_off, child_seg, decrement)
        return orc.call_far(0x30101, [ACTOR & 0xF | 0, ACTOR >> 4, CHILD & 0xF, CHILD >> 4, decrement])[0]

    # 1) sentinel child skips: magnitude unchanged, returns 1
    setup(0, 0x80, 10)
    ax = call(3)
    m = orc.r16(CHILD + 0x12)
    if not (ax == 1 and m == 10):
        print(f"EXT sentinel MISMATCH ax={ax} mag={m}"); failures += 1
    # 2) inactive source skips
    setup(0x80, 0, 10)
    ax = call(3); m = orc.r16(CHILD + 0x12)
    if not (ax == 1 and m == 10):
        print(f"EXT inactive MISMATCH ax={ax} mag={m}"); failures += 1
    # 3) normal decrement: raw 16-bit subtract, no removal
    setup(0, 0, 10)
    ax = call(3); m = orc.r16(CHILD + 0x12)
    if not (ax == 1 and m == 7):
        print(f"EXT subtract MISMATCH ax={ax} mag={m}"); failures += 1
    # 4) wrapping subtract past zero does NOT remove (only exact zero does)
    setup(0, 0, 5)
    ax = call(6); m = orc.r16(CHILD + 0x12)
    if not (ax == 1 and m == 0xFFFF):
        print(f"EXT wrap MISMATCH ax={ax} mag={m:#x}"); failures += 1
    print(f"status extension (0x30101): {'OK' if failures == 0 else 'MISMATCHES'} (4 scenarios)")
    return failures

def main():
    f = check_one_to() + check_extension_handler()
    return 0 if f == 0 else 1

if __name__ == "__main__":
    raise SystemExit(main())
