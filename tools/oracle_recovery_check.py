"""Execution-verify cb134 (1bbc:0f01): the healthy-band recovery."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

G = 0x40570; ACT = 0x62000; CH = 0x63000; WEAK = 0x63400

def run(meter, with_weak):
    orc = Oracle()
    prints = []
    orc.stub_far(0x074e, 0x030b, lambda o: prints.append("p"))
    orc.stub_far(0x074e, 0x061e, lambda o: prints.append("pc"))
    orc.stub_far(0x0f48, 0x005f, lambda o: None)
    orc.stub_far(0x3f4a, 0x0043, lambda o: None)
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    orc.zero(ACT, 0x100); orc.zero(CH, 0x40); orc.zero(WEAK, 0x40)
    # the recovery child (cb134's own record) + optionally the weak 0x81
    orc.w16(CH+0x8, 0x59); orc.w16(CH+0x12, meter)
    if with_weak:
        orc.w16(ACT+0x8, WEAK & 0xF); orc.w16(ACT+0xa, WEAK >> 4)
        orc.w16(WEAK+0x8, 0x81); orc.w16(WEAK+0x12, 1)
    orc.w16(G+0x143, 0x1111); orc.w16(G+0x145, 0x1111)
    try:
        orc.call_far(0x1CAC1, [ACT & 0xF, ACT >> 4, CH & 0xF, CH >> 4], cs=0x1bbc)
    except Exception:
        prints.append("crash")
    # is the weak child still kind 0x81?
    return prints, orc.r16(WEAK+0x8), orc.r16(ACT+0x8), orc.r16(WEAK+0xc)

for name, meter, weak in [("healthy 100 + weak", 100, 1), ("starving 5 + weak", 5, 1), ("healthy no weak", 100, 0)]:
    prints, wk, head, flags = run(meter, weak)
    print(f"{name}: weak-kind={wk:#x} head={head:#x} weak-flags={flags:#x} prints={prints}")
