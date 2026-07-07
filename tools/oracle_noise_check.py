"""cb85 with a kind-0x98 noise record at the listener's tile."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

ACT, BODY, CH, NOISE = 0x62000, 0x62800, 0x63000, 0x67000
def run(seed):
    o = Oracle()
    prints=[]
    def printer(x):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
        sp=x.uc.reg_read(UC_X86_REG_SP); ss=x.uc.reg_read(UC_X86_REG_SS)
        prints.append(x.r16(ss*16+sp+4))
    o.stub_far(0x074e, 0x030b, printer)
    o.stub_far(0x074e, 0x061e, lambda x: prints.append(-1))
    o.stub_far(0x3625, 0x1249, lambda x: None)
    def high_roll(x):
        from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX
        x.uc.reg_write(UC_X86_REG_AX, 15)
        x.uc.reg_write(UC_X86_REG_DX, 0)
    o.stub_far(0x074e, 0x0573, high_roll)
    o.zero(ACT, 0x100); o.zero(BODY, 0x80); o.zero(CH, 0x40); o.zero(NOISE, 0x40)
    o.w16(ACT+0x14, BODY & 0xF); o.w16(ACT+0x16, BODY >> 4)
    o.w16(BODY+0x8, 0x7777)
    o.w8(ACT+0x2b, 2); o.w8(ACT+0x2c, 3)
    o.w16(CH+0x8, 0x7777); o.w16(CH+0x12, 10)
    o.w16(NOISE+0x8, 0x98)
    GRID=0x80000
    o.zero(GRID, 100*0x190)
    o.w16(0x40570+0x108, 0x0000); o.w16(0x40570+0x10a, GRID >> 4)
    # the tile-EFFECT chain at (2,3): cell+4 -> [40ac:0x12]
    cell = GRID + 2*0x190 + 3*8
    o.w16(cell+4, 1)
    EPTR = 0x65000
    o.zero(EPTR, 0x40)
    o.w16(0x40AC0+0x12, EPTR & 0xF); o.w16(0x40AC0+0x14, EPTR >> 4)
    o.w16(EPTR+4, NOISE & 0xF); o.w16(EPTR+6, NOISE >> 4)
    o.w16(0x40570+0x143, ACT & 0xF); o.w16(0x40570+0x145, ACT >> 4)
    o.w16(0x40570+0x135, ACT & 0xF); o.w16(0x40570+0x137, ACT >> 4)
    o.w16(0x53400, seed); o.w16(0x53402, 0)
    # the RTL vector [041d:0x70]: plant a retf and point the vector at it
    o.uc.mem_write(0x9F000, b"\xcb")
    o.w16(NOISE+0x70, 0x0000); o.w16(NOISE+0x72, 0x9F00)
    from unicorn import UC_HOOK_CODE
    import collections
    ring = collections.deque(maxlen=40)
    def code_hk(uc, addr, size, _):
        if addr == 0x29B7:
            from unicorn.x86_const import UC_X86_REG_DS
            run.ds_at_call = uc.reg_read(UC_X86_REG_DS)
        if not ring or ring[-1] != addr:
            ring.append(addr)
    o.uc.hook_add(UC_HOOK_CODE, code_hk)
    from unicorn import UC_HOOK_MEM_READ
    touched = []
    def rd_hk(uc, access, address, size, value, _):
        if NOISE <= address < NOISE+0x20:
            touched.append(hex(address - NOISE))
    o.uc.hook_add(UC_HOOK_MEM_READ, rd_hk)
    run.touched = touched
    run.ring = ring
    try:
        o.call_far(0x2B079, [ACT & 0xF, ACT >> 4, CH & 0xF, CH >> 4], cs=0x2844)
    except Exception as e:
        from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP
        pc = o.uc.reg_read(UC_X86_REG_CS)*16 + o.uc.reg_read(UC_X86_REG_IP)
        prints.append(f"crash@{pc:#x}")
    return prints, hex(o.r16(ACT+0xc)), hex(o.r16(ACT+0xe))

prints, tc, te = run(1)
print(f"prints={prints}, target={tc}/{te}")
print("noise-record reads:", run.touched[:8] or "NEVER TOUCHED")
print("ring tail:", [hex(a) for a in run.ring][-6:])
print("ds at the call:", hex(getattr(run, "ds_at_call", 0)))
