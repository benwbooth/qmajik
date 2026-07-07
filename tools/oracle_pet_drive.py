"""Execution-verify the parley gates (0x292D2): alignment outcome."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

G = 0x40570; PL = 0x62000; MO = 0x62800

def run(alignment, mx=1, my=0, awareness=None):
    orc = Oracle()
    prints = []
    def printer(o):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS
        sp=o.uc.reg_read(UC_X86_REG_SP); ss=o.uc.reg_read(UC_X86_REG_SS)
        prints.append(o.r16(ss*16+sp+4))
    orc.stub_far(0x074e, 0x030b, printer)
    orc.stub_far(0x074e, 0x061e, lambda o: prints.append(-1))
    orc.stub_far(0x0f48, 0x005f, lambda o: None)
    orc.stub_far(0x3f4a, 0x0043, lambda o: None)
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    keys = list(getattr(run, 'feed', []))
    def key_reader(o):
        from unicorn.x86_const import UC_X86_REG_AX
        o.uc.reg_write(UC_X86_REG_AX, keys.pop(0) if keys else 0x1b)
    orc.stub_far(0x041d, 0x3114, key_reader)
    # the crosshair chooser: return the monster's position in AX/DX? — the
    # caller reads the selected actor; stub to write the monster far ptr
    # into the expected out param is unknown — instead return coords in ax,dx
    def chooser(o):
        from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_SP, UC_X86_REG_SS
        sp=o.uc.reg_read(UC_X86_REG_SP); ss=o.uc.reg_read(UC_X86_REG_SS)
        base=ss*16+sp+4  # past ret ip:cs
        ox_off=o.r16(base+4); ox_seg=o.r16(base+6)
        oy_off=o.r16(base+8); oy_seg=o.r16(base+10)
        o.w16(ox_seg*16+ox_off, mx); o.w16(oy_seg*16+oy_off, my)
        o.uc.reg_write(UC_X86_REG_AX, 1)
    orc.stub_far(0x1bbc, 0x048e, chooser)
    # the RTL video family: every entry matching the patched-DS prologue
    # (push bp; mov bp,sp; push ds; mov ds,[cs:0x1c2]) goes wild on the
    # raw image — stub them all.
    import struct as _st
    _img = open("analysis/disasm/majik/raw/majik_load.bin","rb").read()
    _pat = bytes([0x55,0x8b,0xec,0x1e,0x2e,0x8e,0x1e,0xc2,0x01])
    _j = 0
    while True:
        _i = _img.find(_pat, _j, 0x8000)
        if _i < 0: break
        orc.stub_far(0x0000, _i, lambda o: None)
        _j = _i + 1
    orc.zero(PL, 0x100); orc.zero(MO, 0x100)
    # the actor-at-position linkage: tile cell (x*0x190+y*8)+2 = actor
    # index -> [40ac:0xe] pointer array entry -> the monster.
    CELLS, APTR = 0x64000, 0x65000
    orc.zero(CELLS, 0x800); orc.zero(APTR, 0x40)
    orc.w16(0x40570+0x108, CELLS & 0xF); orc.w16(0x40570+0x10a, CELLS >> 4)
    cell = CELLS + mx*0x190 + my*8
    orc.w16(cell+2, 1)  # actor index 1
    orc.w16(0x40AC0+0xe, APTR & 0xF); orc.w16(0x40AC0+0x10, APTR >> 4)
    orc.w16(APTR+4, MO & 0xF); orc.w16(APTR+6, MO >> 4)  # entry 1 (stride 4)
    # player at (0,0), monster at (mx,my) adjacent
    orc.w8(MO+0x2b, mx); orc.w8(MO+0x2c, my)
    orc.w8(MO+0x2f, alignment)
    if getattr(run, 'tamed', False):
        orc.w16(MO+0xc, PL & 0xF); orc.w16(MO+0xe, PL >> 4)
    if getattr(run, 'townsperson', False):
        orc.w8(MO+0x26, 0x11)
    if getattr(run, 'trainer', False):
        orc.w8(MO+0x26, 0x6)
    if getattr(run, 'pack_item', False):
        GIFT = 0x6b000
        orc.zero(GIFT, 0x40)
        orc.w16(GIFT+0x8, 0x30)
        orc.w16(GIFT+0x12, getattr(run, 'gift_mag', 100))
        orc.w16(PL+0x18, GIFT & 0xF); orc.w16(PL+0x1a, GIFT >> 4)
    if awareness is not None:
        BODY = 0x66800
        orc.zero(BODY, 0x40)
        orc.w16(MO+0x14, BODY & 0xF); orc.w16(MO+0x16, BODY >> 4)
        orc.w8(BODY+0x7, awareness)
        orc.w8(BODY+0x9, 12)  # int score base (body +0x9): pass the >=10 dumb gate
    orc.w16(G+0x143, PL & 0xF); orc.w16(G+0x145, PL >> 4)
    # actor chain for the position lookup
    orc.w16(G+0x13f, MO & 0xF); orc.w16(G+0x141, MO >> 4)
    from unicorn import UC_HOOK_CODE, UC_HOOK_BLOCK
    import collections
    ring = collections.deque(maxlen=16)
    last_valid = [0]
    def block_hk(uc, addr, size, _):
        if addr < 0x54000:
            last_valid[0] = addr
        elif last_valid[0]:
            prints.append(f"WILD-JUMP from block {last_valid[0]:#x}")
            last_valid[0] = 0
    orc.uc.hook_add(UC_HOOK_BLOCK, block_hk)
    from unicorn import UC_HOOK_INTR
    from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_EFLAGS
    def intr_hk(uc, intno, _):
        # no-op DOS/BIOS interrupts: clear CF, zero AX
        fl = uc.reg_read(UC_X86_REG_EFLAGS)
        uc.reg_write(UC_X86_REG_EFLAGS, fl & ~1)
        uc.reg_write(UC_X86_REG_AX, 0)
    orc.uc.hook_add(UC_HOOK_INTR, intr_hk)
    orc.uc.hook_add(UC_HOOK_CODE, lambda uc,a,sz,_: ring.append(a))
    try:
        orc.call_far(0x26176, [PL & 0xF, PL >> 4, MO & 0xF, MO >> 4], cs=0x254c)
    except Exception as e:
        valid=[hex(a) for a in ring if a < 0x54000]
        prints.append(f"CRASH; last valid pcs {valid[-8:]}")
    return prints

run.tamed = True
for key in (0x0d, ord('g'), ord('t'), ord('c'), ord('w')):
    run.feed = [key]
    out = run(0, awareness=0)
    label = 'CR' if key == 0x0d else chr(key)
    print(f"'{label}': prints={out}")
