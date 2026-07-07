"""Execution-verify the night effect (0x3C025): family-5 wake gates."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

G = 0x40570; A1 = 0x62000; PL = 0x62800

def run(family, asleep, ax_los=None):
    orc = Oracle()
    events = []
    orc.stub_far(0x074e, 0x030b, lambda o: events.append("print"))
    orc.stub_far(0x074e, 0x061e, lambda o: events.append("printc"))
    orc.stub_far(0x0f48, 0x005f, lambda o: events.append("name"))
    orc.stub_far(0x3f4a, 0x0043, lambda o: events.append("fmt"))
    if ax_los is not None:
        def los(o):
            from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX
            o.uc.reg_write(UC_X86_REG_AX, ax_los)
            o.uc.reg_write(UC_X86_REG_DX, 0)
        orc.stub_far(0x041d, 0x0ea1, los)
    orc.zero(A1, 0x100); orc.zero(PL, 0x100)
    # chain: [4057:0x13f] -> A1 -> null
    orc.w16(G+0x13f, A1 & 0xF); orc.w16(G+0x141, A1 >> 4)
    orc.w8(A1+0x27, family)
    if asleep:
        orc.w8(A1+0x2d, orc.r8(A1+0x2d) | 0x2)
    # current actor = PL (not A1)
    orc.w16(G+0x143, PL & 0xF); orc.w16(G+0x145, PL >> 4)
    orc.call_far(0x3C025, [], cs=0x3ac8)
    return events, orc.r8(A1+0x2d)

for name, fam, asleep, los, want_wake in [
    ("family5 asleep, LOS",    5, True,  1, True),
    ("family5 asleep, no LOS", 5, True,  0, False),
    ("family5 awake",          5, False, 1, False),
    ("family0 asleep, LOS",    0, True,  1, False),
]:
    events, flags = run(fam, asleep, los)
    woke = (flags & 0x2) == 0 if asleep else None
    print(f"{name}: events={events} flags={flags:#x} woke={woke} want={want_wake}")
