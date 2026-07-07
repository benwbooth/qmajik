"""Execution-verify the win-condition counter (0xee97)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_AX

ACT, ITEM = 0x62000, 0x69000
def run(group, count):
    o = Oracle()
    o.zero(ACT, 0x100)
    # a chain of `count` items of the group on the actor's inventory
    prev_off, prev_seg = 0, 0
    for i in range(count):
        rec = ITEM + i*0x40
        o.zero(rec, 0x40)
        o.w8(rec+0x13, group)
        o.w8(rec+0x12, 0)
        o.w8(rec+0xf, 7)      # the gem-class byte
        o.w16(rec+0x10, 0x1)  # the counted flag
        o.w16(rec+0, prev_off); o.w16(rec+2, prev_seg)
        prev_off, prev_seg = (rec % 16), rec >> 4
    o.w16(ACT+0x18, prev_off); o.w16(ACT+0x1a, prev_seg)
    # table-backed: real variants exist in the load image's tables; the
    # items carry variant 0 of the group.
    o.call_far(0xEE97, [ACT & 0xF, ACT >> 4, ITEM & 0xF, ITEM >> 4], cs=0xd01)
    return o.uc.reg_read(UC_X86_REG_AX)

for group, count in ((7, 3), (7, 13), (1, 13)):
    print(f"group={group} count={count}: AX={run(group, count)}")
