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
    orc.w16(G+0x120, depth)
    # a known RNG seed ([5340:0x0] dword) for the reference vector
    orc.w16(0x53400, 0x1234); orc.w16(0x53402, 0)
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
    # dump the block-allocated actor + the free-list child records
    recs = []
    for rec in (0x6A000, 0x6A100, 0x67000):
        recs.append({
            'type': orc.r8(rec+0x26), 'family': orc.r8(rec+0x27),
            'power': orc.r8(rec+0x28), 'x': orc.r8(rec+0x2b), 'y': orc.r8(rec+0x2c),
            'kind': orc.r16(rec+0x8), 'mag': orc.r16(rec+0x12),
        })
    return events, (off, seg), placed, recs

for name, args in [("group9 depth75 single", (9, 4, 75, 0xFFFF))]:
    ev, head, placed, recs = run(*args)
    print(f"{name}: placed={placed[:2]}")
    for i, r in enumerate(recs):
        print(f"  rec{i}: {r}")
