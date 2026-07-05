#!/usr/bin/env python3
import struct, sys
sys.path.insert(0, __file__.rsplit('/',1)[0])
from emu_oracle import Oracle, GRID_FLAT, GRID_SEG, FARPTR_108, setup_grid, set_word6
from unicorn import UcError
from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_IP
from collections import Counter

DEPTH_FLAT = 0x4057*16 + 0x120
def w6(orc,x,y): return orc.r16(GRID_FLAT + x*0x190 + y*8 + 6)
def fill(orc, code):
    for x in range(100):
        for y in range(50): set_word6(orc, x, y, code)
def dump(orc, cx, cy, rx=24, ry=13, title=""):
    c=Counter()
    for x in range(100):
        for y in range(50): c[w6(orc,x,y)]+=1
    print(f"--- {title} ---")
    print("  histogram:", dict(sorted(c.items())))
    glyph={0:'.',2:' ',3:'#',8:'@'}
    for y in range(max(0,cy-ry), min(50,cy+ry+1)):
        print("  "+"".join(glyph.get(w6(orc,x,y), str(w6(orc,x,y)%10)) for x in range(max(0,cx-rx),min(100,cx+rx+1))))
def run(flat,args,title,depth=5,prefill=3):
    orc=Oracle(); setup_grid(orc)
    if prefill is not None: fill(orc,prefill)
    orc.w16(DEPTH_FLAT,depth)
    try: orc.call_far(0x97c6,[])
    except UcError: pass
    try:
        ax,dx=orc.call_far(flat,args,max_insns=8_000_000)
        title+=f" [AX={ax}]"
    except UcError as e:
        ip=orc.uc.reg_read(UC_X86_REG_IP); cs=orc.uc.reg_read(UC_X86_REG_CS)
        title+=f" [FAULT {e} at cs:ip={cs:04x}:{ip:04x} flat={cs*16+ip:05x}]"
    dump(orc,40,25,title=title)
    print()
if __name__=="__main__":
    run(0x8bca,[0,0,40,25],"8bca(0,0,40,25)")
    run(0x7b44,[20,15,60,35,2],"7b44(20,15,60,35,code=2)")
    run(0x7b44,[20,15,60,35,0],"7b44(20,15,60,35,code=0)")
    run(0x7b44,[20,15,60,35,6],"7b44(20,15,60,35,code=6)")
    # faulting ones: report fault IP
    for f,n,d in [(0x8de5,"8de5",5),(0x8b1e,"8b1e",5),(0x87e9,"87e9",5),(0x987f,"987f",12)]:
        run(f,[40,25],n,depth=d)
