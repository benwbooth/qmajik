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
        # the walked items are GEMS (group 7 variant 1, row 0x4150)
        o.w8(rec+0x13, 7)
        o.w8(rec+0x12, 1)
        o.w8(rec+0xf, 7)      # the gem-class byte
        o.w16(rec+0x10, 0x1)  # the counted flag
        o.w16(rec+0, prev_off); o.w16(rec+2, prev_seg)
        prev_off, prev_seg = (rec % 16), rec >> 4
    o.w16(ACT+0x18, prev_off); o.w16(ACT+0x1a, prev_seg)
    run.head = ITEM + (count-1)*0x40
    # table-backed: real variants exist in the load image's tables; the
    # items carry variant 0 of the group.
    from unicorn import UC_HOOK_CODE
    import collections
    ring = collections.deque(maxlen=30)
    def hk(uc, addr, size, _):
        if addr == 0xEEDF:
            from unicorn.x86_const import UC_X86_REG_BX, UC_X86_REG_CX
            run.row = uc.reg_read(UC_X86_REG_BX)
            run.seg = uc.reg_read(UC_X86_REG_CX)
        if 0xEE97 <= addr < 0xF000:
            if not ring or ring[-1] != addr:
                ring.append(addr)
    o.uc.hook_add(UC_HOOK_CODE, hk)
    run.ring = ring
    head = getattr(run, 'head', ITEM)
    # the reference (arg2) = the shield: a separate record
    REF = 0x6d000
    o.zero(REF, 0x40)
    o.w8(REF+0x13, 3); o.w8(REF+0x12, 3)
    o.w8(REF+0xf, 7); o.w16(REF+0x10, 0x1)
    o.w16(REF+0, head % 16); o.w16(REF+2, head >> 4)
    head = REF
    o.call_far(0xEE97, [ACT & 0xF, ACT >> 4, head % 16, head >> 4], cs=0xd01)
    return o.uc.reg_read(UC_X86_REG_AX)

# the reference: the SHIELD (3,3); the chain: gems
run.variant = 3
ax = run(3, 13)
print(f"group 3 v3: AX={ax}, row={getattr(run,'row',0):#x}")
print("path:", [hex(a) for a in run.ring][-12:])
