#!/usr/bin/env python3
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import oracle_command_check as occ
from emu_oracle import Oracle
from unicorn import UC_HOOK_CODE

# monkey-patch run() to trace the cb5 body
trace = []
orig_run = occ.run
def traced_run(skill):
    global trace
    trace = []
    import types
    orc_holder = {}
    # inline re-implementation with a trace hook
    orc = Oracle()
    ctx = occ.Ctx()
    for seg, off in occ.STUBS:
        orc.stub_far(seg, off, lambda o: None)
    orc.stub_far(0x041d, 0x2521, ctx.record_create)
    orc.stub_far(0x21b3, 0x00f9, ctx.record_create)
    orc.stub_far(0x21b3, 0x01cb, lambda o: None)
    for b in (occ.VIC, occ.VIC_BODY, occ.TRIG, occ.SKILL):
        orc.zero(b, 0x80)
    orc.w16(occ.VIC + 0x14, occ.VIC_BODY & 0xF); orc.w16(occ.VIC + 0x16, occ.VIC_BODY >> 4)
    orc.w16(occ.TRIG + 0x8, 0x8008)
    orc.w16(occ.TRIG + 0x12, 5)
    orc.w16(0x40570 + 0x143, 0x1111); orc.w16(0x40570 + 0x145, 0x1111)
    orc.w16(0x40570 + 0x13f, 0); orc.w16(0x40570 + 0x141, 0)
    orc.w16(0x53400, 0x1234); orc.w16(0x53402, 0)
    def hook(uc, address, size, _):
        if 0x22980 <= address <= 0x22E00:
            trace.append(address)
    orc.uc.hook_add(UC_HOOK_CODE, hook)
    orc.call_far(0x22BA3, [occ.VIC & 0xF, occ.VIC >> 4, occ.TRIG & 0xF, occ.TRIG >> 4])
    return len(ctx.creates) > 0

obeyed = traced_run(None)
print("obeyed:", obeyed)
# unique milestones
seen = sorted(set(trace))
print("milestones:", [hex(a) for a in seen if a in (0x22989, 0x229B2, 0x229B5, 0x22A2E, 0x22A3E, 0x22A43, 0x22A88, 0x22BC8, 0x22BD4, 0x22BDA, 0x22BDF, 0x22C16, 0x22C73, 0x22CB9, 0x22D4A)])
print("last executed:", hex(trace[-1]) if trace else None)
