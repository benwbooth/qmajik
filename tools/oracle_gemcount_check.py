"""The win count: a shield reference over a gem chain (0xee97)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle
from unicorn.x86_const import UC_X86_REG_AX

ACT, GEMS, REF = 0x62000, 0x69000, 0x6d000
def run(count):
    o = Oracle()
    prints=[]
    def printer(x):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
        sp=x.uc.reg_read(UC_X86_REG_SP); ss=x.uc.reg_read(UC_X86_REG_SS)
        prints.append(x.r16(ss*16+sp+4))
    o.stub_far(0x074e, 0x030b, printer)
    run.prints = prints
    for seg, off in ((0x074e,0x061e),(0x3625,0x1249),(0x3f4a,0x0043),(0x074e,0x0573)):
        o.stub_far(seg, off, lambda x: None)
    o.zero(ACT, 0x100)
    prev_off, prev_seg = 0, 0
    for i in range(count):
        rec = GEMS + i*0x40
        o.zero(rec, 0x40)
        o.w8(rec+0x13, 7); o.w8(rec+0x12, 1)   # the gem (7,1)
        o.w8(rec+0xf, 7); o.w16(rec+0x10, 0x1)
        o.w16(rec+0, prev_off); o.w16(rec+2, prev_seg)
        prev_off, prev_seg = rec % 16, rec >> 4
    o.zero(REF, 0x40)
    o.w8(REF+0x13, 3); o.w8(REF+0x12, 3)       # the shield (3,3)
    o.w8(REF+0xf, 7); o.w16(REF+0x10, 0x1)
    o.w16(REF+0, prev_off); o.w16(REF+2, prev_seg)
    from unicorn import UC_HOOK_CODE
    import collections
    ring = collections.deque(maxlen=24)
    cursors = []
    def hk(uc, addr, size, _):
        if addr == 0xEF9C:
            from unicorn.x86_const import UC_X86_REG_BP, UC_X86_REG_SS
            bp = uc.reg_read(UC_X86_REG_BP); ss = uc.reg_read(UC_X86_REG_SS)
            off = int.from_bytes(uc.mem_read(ss*16+bp-4, 2), 'little')
            seg = int.from_bytes(uc.mem_read(ss*16+bp-2, 2), 'little')
            cursors.append(f"{seg:04x}:{off:04x}")
        if 0xEE97 <= addr < 0xF000 and (not ring or ring[-1] != addr):
            ring.append(addr)
    run.cursors = cursors
    o.uc.hook_add(UC_HOOK_CODE, hk)
    run.ring = ring
    o.call_far(0xEE97, [ACT & 0xF, ACT >> 4, REF % 16, REF >> 4], cs=0xd01)
    from unicorn.x86_const import UC_X86_REG_DX
    run.dx = o.uc.reg_read(UC_X86_REG_DX)
    run.win_flag = o.r16(0x40570+0x139)
    return o.uc.reg_read(UC_X86_REG_AX)

for n in (12, 13):
    ax = run(n)
    print(f"{n} gems: prints={run.prints}")
