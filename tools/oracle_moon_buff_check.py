"""Execution-verify the full-moon buff gates (0x3BE11)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

G = 0x40570
A1, A2, CH = 0x62000, 0x62800, 0x63000

def run(depth, fam1, child_kind, child_mag, fam2):
    orc = Oracle()
    prints = []
    def printer(o):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
        sp = o.uc.reg_read(UC_X86_REG_SP); ss = o.uc.reg_read(UC_X86_REG_SS)
        prints.append(o.r16(ss * 16 + sp + 4))
    orc.stub_far(0x074e, 0x030b, printer)
    orc.stub_far(0x074e, 0x061e, lambda o: prints.append("composed"))
    orc.stub_far(0x2f51, 0x41f9, lambda o: prints.append("buff_call"))
    orc.zero(A1, 0x100); orc.zero(A2, 0x100); orc.zero(CH, 0x40)
    # chain: [4057:0x13f] -> A1 -> A2 -> null (link at +0)
    orc.w16(G+0x13f, A1 & 0xF); orc.w16(G+0x141, A1 >> 4)
    orc.w16(A1+0, A2 & 0xF); orc.w16(A1+2, A2 >> 4)
    orc.w16(A2+0, 0); orc.w16(A2+2, 0)
    orc.w8(A1+0x27, fam1); orc.w8(A2+0x27, fam2)
    # A1's child chain head far ptr at +0x8 (off) / +0xa (seg)
    orc.w16(A1+0x8, CH & 0xF); orc.w16(A1+0xa, CH >> 4)
    orc.w16(CH+0x8, child_kind); orc.w16(CH+0x12, child_mag)
    orc.w16(G+0x120, depth)
    orc.call_far(0x3BE11, [], cs=0x3ac8)
    return prints

cases = [
    ("depth 9 gate: nothing", run(9, 0, 0x1c, 0x1b, 5), []),
]
print("depth-9 gate:", run(9, 0, 0x1c, 0, 5))
print("family 0 fresh (mag 0):", run(10, 0, 0x1c, 0, 5))
print("family 0 already-buffed (mag 0x1b):", run(10, 0, 0x1c, 0x1b, 5))
print("family 5 (non-lyc) fresh:", run(10, 5, 0x1c, 0, 5))
print("family 2 fresh:", run(10, 2, 0x1c, 0, 5))
print("family 0xd fresh:", run(10, 0xd, 0x1c, 0, 5))
