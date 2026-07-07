import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn import UC_HOOK_CODE

G = 0x40570; A1, CH = 0x62000, 0x63000
orc = Oracle()
orc.stub_far(0x074e, 0x030b, lambda o: None)
orc.stub_far(0x074e, 0x061e, lambda o: None)
orc.zero(A1, 0x100); orc.zero(CH, 0x40)
orc.w16(G+0x13f, A1 & 0xF); orc.w16(G+0x141, A1 >> 4)
orc.w16(A1+0, 0); orc.w16(A1+2, 0)
orc.w8(A1+0x27, 0)
orc.w16(A1+0x8, CH & 0xF); orc.w16(A1+0xa, CH >> 4)
orc.w16(CH+0x8, 0x1c); orc.w16(CH+0x12, 0)
orc.w16(G+0x120, 10)
trace = []
def hk(uc, addr, size, _):
    if 0x3BE11 <= addr <= 0x3C030 and (not trace or trace[-1] != addr):
        trace.append(addr)
orc.uc.hook_add(UC_HOOK_CODE, hk)
orc.call_far(0x3BE11, [], cs=0x3ac8)
mid=[hex(a) for a in trace if 0x3be5d<=a<=0x3c010]
print("decision pcs:", mid[:35])
