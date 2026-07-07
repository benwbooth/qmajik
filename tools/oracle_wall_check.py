"""Execution-verify cb175 (0x320f9): the wall write."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu_oracle import Oracle

G = 0x40570
def run(word6):
    orc = Oracle()
    prints=[]
    orc.stub_far(0x074e, 0x030b, lambda o: prints.append("p"))
    orc.stub_far(0x074e, 0x061e, lambda o: prints.append("pc"))
    orc.stub_far(0x3625, 0x1249, lambda o: None)
    GRID=0x80000
    orc.zero(GRID, 100*0x190)
    orc.w16(G+0x108, 0x0000); orc.w16(G+0x10a, GRID >> 4)
    # target tile (2,3): cell = base + x*0x190 + y*8; word6 at +6
    cell = GRID + 2*0x190 + 3*8
    orc.w16(cell+6, word6)
    # args guess: (x, y) like the generator's tile fns
    orc.call_far(0x320F9, [0, 0, 2, 3], cs=0x2f51)
    return prints, orc.r16(cell+6)

for w in (2, 3):
    prints, after = run(w)
    print(f"word6={w}: after={after} prints={len(prints)}")
