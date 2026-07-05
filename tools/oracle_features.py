#!/usr/bin/env python3
"""Run each map-gen feature function in isolation and dump the word6 terrain it
paints. Grid pre-filled with 3 (soft wall) like the real pre-generation state,
hard-wall border via 0x97c6. We call feature(x,y) at (40,25) and print a window.

Object-placement sub-calls may fault (no heap/tables); we catch the fault and
still dump whatever terrain was painted before the fault.
"""
import struct, sys
sys.path.insert(0, __file__.rsplit('/',1)[0])
from emu_oracle import Oracle, GRID_FLAT, GRID_SEG, FARPTR_108, setup_grid, set_word6
from unicorn import UcError
from unicorn.x86_const import UC_X86_REG_AX

DEPTH_FLAT = 0x4057*16 + 0x120

def w6(orc,x,y):
    return orc.r16(GRID_FLAT + x*0x190 + y*8 + 6)

def fill(orc, code):
    for x in range(100):
        for y in range(50):
            set_word6(orc, x, y, code)

def dump_window(orc, cx, cy, rx=22, ry=12, title=""):
    print(f"--- {title}: window x[{cx-rx}..{cx+rx}] y[{cy-ry}..{cy+ry}] ---")
    # count codes
    from collections import Counter
    c=Counter()
    for x in range(100):
        for y in range(50):
            c[w6(orc,x,y)]+=1
    print("  full-grid word6 histogram:", dict(sorted(c.items())))
    glyph={0:'.',2:' ',3:'#',8:'@'}
    for y in range(max(0,cy-ry), min(50,cy+ry+1)):
        row=[]
        for x in range(max(0,cx-rx), min(100,cx+rx+1)):
            v=w6(orc,x,y)
            row.append(glyph.get(v, str(v%10)))
        print("  "+"".join(row))

def run_feature(flat, args, title, depth=5, prefill=3, seed=None):
    orc=Oracle()
    setup_grid(orc)
    if prefill is not None:
        fill(orc, prefill)
    orc.w16(DEPTH_FLAT, depth)
    # hard-wall border like 0x97c6
    try:
        orc.call_far(0xc7c6 if False else 0x97c6, [])
    except UcError as e:
        pass
    faulted=None
    try:
        ax,dx=orc.call_far(flat, args, max_insns=5_000_000)
        title+=f" [ret AX={ax}]"
    except UcError as e:
        faulted=str(e)
        title+=f" [FAULT after paint: {faulted}]"
    dump_window(orc, 40, 25, title=title)
    print()

if __name__=="__main__":
    # feature(x=40,y=25)
    for flat,name in [(0x7f04,"7f04"),(0x8063,"8063"),(0x83a2,"83a2"),
                      (0x869b,"869b"),(0x8de5,"8de5"),(0x8b1e,"8b1e"),
                      (0x87e9,"87e9"),(0x987f,"987f depth=10")]:
        d=10 if name.startswith("987f") else 5
        run_feature(flat,[40,25],name,depth=d)
    # 8bca(0,0,x,y)
    run_feature(0x8bca,[0,0,40,25],"8bca(0,0,40,25)")
    # 7b44 region placer: (x1,y1,x2,y2,code)
    run_feature(0x7b44,[20,15,60,35,2],"7b44(20,15,60,35,code=2)")
    run_feature(0x7b44,[20,15,60,35,0],"7b44(20,15,60,35,code=0)")
