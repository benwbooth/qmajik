"""Execution-verify cb57 (21b3:2a88): the on-hit poison applier."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

G = 0x40570; VICTIM = 0x62000; SRC = 0x63000

def run():
    orc = Oracle()
    prints = []
    orc.stub_far(0x074e, 0x030b, lambda o: prints.append("p"))
    orc.stub_far(0x074e, 0x061e, lambda o: prints.append("pc"))
    orc.stub_far(0x0f48, 0x005f, lambda o: None)
    orc.stub_far(0x3f4a, 0x0043, lambda o: None)
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    orc.zero(VICTIM, 0x100); orc.zero(SRC, 0x40)
    # seed the record allocator's free list ([513b:0x1be]) with scratch
    # records chained at +0.
    FREE = 0x67000
    orc.zero(FREE, 0x200)
    for i in range(4):
        rec = FREE + i*0x40
        nxt = FREE + (i+1)*0x40 if i < 3 else 0
        orc.w16(rec+0, nxt & 0xF if nxt else 0); orc.w16(rec+2, nxt >> 4 if nxt else 0)
    orc.w16(0x513B0+0x1be, FREE & 0xF); orc.w16(0x513B0+0x1c0, FREE >> 4)
    # the poison source child (the weapon's kind-0x4c record)
    orc.w16(SRC+0x8, 0x4c); orc.w16(SRC+0x12, 5)
    orc.w16(G+0x143, 0x1111); orc.w16(G+0x145, 0x1111)
    try:
        orc.call_far(0x245B8, [VICTIM & 0xF, VICTIM >> 4, SRC & 0xF, SRC >> 4], cs=0x21b3)
    except Exception:
        prints.append("crash")
    # did the victim gain a child (head set)?
    head_off = orc.r16(VICTIM+0x8); head_seg = orc.r16(VICTIM+0xa)
    kind = orc.r16(head_seg*16+head_off+0x8) if (head_off or head_seg) else 0
    return prints, (head_off, head_seg), kind

prints, head, kind = run()
print(f"victim child head={head} kind={kind:#x} prints={prints}")
