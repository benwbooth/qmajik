#!/usr/bin/env python3
import sys
sys.path.insert(0, __file__.rsplit('/',1)[0])
from emu_oracle import Oracle, GRID_FLAT, setup_grid, set_word6
from unicorn import UcError
from collections import Counter
DEPTH_FLAT=0x4057*16+0x120
def w6(o,x,y): return o.r16(GRID_FLAT+x*0x190+y*8+6)
def hist(o):
    c=Counter()
    for x in range(100):
        for y in range(50): c[w6(o,x,y)]+=1
    return dict(sorted(c.items()))
def fill(o,code):
    for x in range(100):
        for y in range(50): set_word6(o,x,y,code)

orc=Oracle(); setup_grid(orc); orc.w16(DEPTH_FLAT,5)
# paint: fill 3, border 8, a disk of 6 via 8063, sparse 8 via 7f04
fill(orc,3)
try: orc.call_far(0x97c6,[])
except UcError: pass
orc.call_far(0x8063,[40,25])  # disk of 6
print("after 8063 disk:", hist(orc))
# now cleanup 6->2
orc.call_far(0x96ea,[])
print("after 96ea (6->2):", hist(orc))
# add interior hard wall 8 patch via 869b then cleanup 8->3
orc.call_far(0x869b,[60,25])
print("after 869b (adds 6 apron + 8 core):", hist(orc))
orc.call_far(0x96ea,[])
print("after 96ea again (6->2):", hist(orc))
orc.call_far(0x9757,[])
print("after 9757 (interior 8->3, border 8 kept):", hist(orc))
# confirm border still 8
print("corner(0,0)=",w6(orc,0,0)," border(50,0)=",w6(orc,50,0)," interior former-core near(60,25)=",w6(orc,60,25))
# confirm 96b7 fills 2 everywhere
orc.call_far(0x96b7,[])
print("after 96b7 (fill floor):", hist(orc))
