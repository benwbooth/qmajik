"""Execution-verify the resist reader (0xd25c near, in the 0x50a4-DS family)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_AX

ACT, CH = 0x62000, 0x63000
def run(resist_mag, with_child=True):
    orc = Oracle()
    orc.zero(ACT, 0x100); orc.zero(CH, 0x40)
    if with_child:
        orc.w16(ACT+0x8, CH & 0xF); orc.w16(ACT+0xa, CH >> 4)
        orc.w16(CH+0x8, 0x1d); orc.w16(CH+0x12, resist_mag)
    # 0xd25c is near code within the cb42/cb68 segment (cs 0x2bd6 region);
    # its flat: the near call from 0x2D3A0 (call 0xd25c) with cs 0x2bd6 →
    # flat = 0x2BD60+0xd25c... that exceeds; the near target resolves as
    # ip 0xd25c under the CALLER's cs: cs=0x2bd6? 0x2BD60+0xD25C=0x38FBC.
    orc.call_far(0x2D25C, [ACT & 0xF, ACT >> 4, 0x1d], cs=0x2bd6)
    return orc.uc.reg_read(UC_X86_REG_AX)

for mag, child in ((0,True),(50,True),(100,True),(0,False)):
    try:
        ax = run(mag, child)
        print(f"mag={mag} child={child}: AX={ax}")
    except Exception as e:
        print(f"mag={mag}: {type(e).__name__}")
