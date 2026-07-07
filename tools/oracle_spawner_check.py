"""Execution-verify the creature spawner (0d01:17b6 = 0xE7C6)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

G = 0x40570

def run(group, variant, depth, count):
    orc = Oracle()
    events = []
    orc.stub_far(0x074e, 0x030b, lambda o: events.append("print"))
    orc.stub_far(0x074e, 0x061e, lambda o: events.append("printc"))
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    # capture the block allocator's outputs to a known arena
    arena = {"next": 0x6A000}
    def block_alloc(o):
        from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_DX
        ptr = arena["next"]; arena["next"] += 0x100
        o.zero(ptr, 0x100)
        o.uc.reg_write(UC_X86_REG_AX, ptr & 0xF)
        o.uc.reg_write(UC_X86_REG_DX, ptr >> 4)
        events.append(f"block@{ptr:#x}")
    orc.stub_far(0x337f, 0x0424, block_alloc)
    def creator(o):
        from unicorn.x86_const import UC_X86_REG_SP, UC_X86_REG_SS, UC_X86_REG_AX, UC_X86_REG_DX
        sp=o.uc.reg_read(UC_X86_REG_SP); ss=o.uc.reg_read(UC_X86_REG_SS)
        args=[o.r16(ss*16+sp+4+i*2) for i in range(6)]
        events.append(f"create{args}")
        ptr = arena["next"]; arena["next"] += 0x100
        o.zero(ptr, 0x100)
        o.uc.reg_write(UC_X86_REG_AX, ptr & 0xF)
        o.uc.reg_write(UC_X86_REG_DX, ptr >> 4)
    orc.stub_far(0x337f, 0x0342, creator)
    # seed the allocator free list generously
    FREE = 0x67000
    orc.zero(FREE, 0x1000)
    for i in range(32):
        rec = FREE + i*0x80
        nxt = FREE + (i+1)*0x80 if i < 31 else 0
        orc.w16(rec+0, nxt & 0xF if nxt else 0); orc.w16(rec+2, nxt >> 4 if nxt else 0)
    orc.w16(0x513B0+0x1be, FREE & 0xF); orc.w16(0x513B0+0x1c0, FREE >> 4)
    # tile cells for placement
    CELLS = 0x64000
    orc.zero(CELLS, 0x8000)
    orc.w16(G+0x108, CELLS & 0xF); orc.w16(G+0x10a, CELLS >> 4)
    orc.w16(G+0x13f, 0); orc.w16(G+0x141, 0)
    # pre-seed the actor pointer array [40ac:0xe] so the spawner's index
    # write has a home
    APTR = 0x6B000
    orc.zero(APTR, 0x400)
    orc.w16(0x40AC0+0xe, APTR & 0xF); orc.w16(0x40AC0+0x10, APTR >> 4)
    orc.w16(G+0x120, depth)
    # a known RNG seed ([5340:0x0] dword) for the reference vector
    orc.w16(0x53400, 0x1234); orc.w16(0x53402, 0)
    from unicorn import UC_HOOK_CODE
    calls = []
    def call_tracer(uc, addr, size, _):
        try:
            b = uc.mem_read(addr, 1)
            if b == b'\x9a':
                import struct as st
                off, seg = st.unpack('<HH', uc.mem_read(addr+1, 4))
                calls.append(seg*16+off)
        except Exception:
            pass
    orc.uc.hook_add(UC_HOOK_CODE, call_tracer)
    try:
        orc.call_far(0xE7C6, [group, variant, depth, count & 0xFFFF], cs=0x0d01, max_insns=2_000_000)
    except Exception as e:
        events.append(f"crash:{type(e).__name__}")
    # any new actor on the chain? plus scan the cells for placements
    off, seg = orc.r16(G+0x13f), orc.r16(G+0x141)
    placed = []
    for idx in range(0, 0x8000, 2):
        v = orc.r16(0x64000+idx)
        if v:
            placed.append((idx, v))
            if len(placed) > 4: break
    # the cell's +2 word is the ACTOR INDEX -> [40ac:0xe] entry -> actor
    aoff = orc.r16(0x40AC0+0xe); aseg = orc.r16(0x40AC0+0x10)
    idx = orc.r16(0x64000+12296+2)
    entry = aseg*16+aoff + idx*4
    act_off = orc.r16(entry); act_seg = orc.r16(entry+2)
    actor = act_seg*16+act_off
    events.append(f"actor-idx {idx} -> {actor:#x}")
    recs = []
    for rec in (0x6A000, 0x6A100, 0x67000):
        recs.append({
            'type': orc.r8(rec+0x26), 'family': orc.r8(rec+0x27),
            'power': orc.r8(rec+0x28), 'x': orc.r8(rec+0x2b), 'y': orc.r8(rec+0x2c),
            'kind': orc.r16(rec+0x8), 'mag': orc.r16(rec+0x12),
        })
    events.append("CALLS:"+",".join(hex(c) for c in dict.fromkeys(calls)))
    return events, (off, seg), placed, recs

for name, args in [("g9 v0", (9, 0, 75, 0xFFFF)), ("g9 v1", (9, 1, 75, 0xFFFF)), ("g9 v4", (9, 4, 75, 0xFFFF))]:
    ev, head, placed, recs = run(*args)
    print([e for e in ev if isinstance(e,str) and e.startswith('create')])
    print([e for e in ev if isinstance(e,str) and e.startswith('CALLS')][:1])
    print(f"  placed={placed[:2]}")
    for i, r in enumerate(recs):
        print(f"  rec{i}: {r}")
