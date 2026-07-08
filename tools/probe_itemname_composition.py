import sys, os
sys.path.insert(0, os.path.join(os.environ["ROOT"], "tools"))
from emu_oracle import Oracle
ITEM=0x62000; CHILD=0x62400; NAMEBUF=0x40ae*16+0x42ea
def nm(kind, mag, base=9):
    o=Oracle()
    for seg,off in [(0x3625,0x1249),(0x074e,0x030b),(0x074e,0x061e)]:
        o.stub_far(seg,off,lambda x:None)
    o.zero(ITEM,0x40); o.zero(CHILD,0x40)
    o.w16(ITEM+0x12, base)
    o.w16(ITEM+0x14, CHILD&0xF); o.w16(ITEM+0x16, CHILD>>4)
    o.w16(CHILD+0x8, kind); o.w16(CHILD+0x12, mag)
    try:
        o.call_far(0xD5F5,[ITEM&0xF, ITEM>>4], cs=0xd01)
        return o.rbytes(NAMEBUF,50).split(b'\x00',1)[0].decode('latin1','replace')
    except Exception: return "exc"
print("CONDITION broken (kind 0x8e):", nm(0x8e, 1))
print("CONDITION burning (kind 0x8012):", nm(0x8012, 1))
print("CHARGES (kind 0x0c, mag 3):", nm(0x0c, 3))
print("QUANTITY (kind 0x0a):")
for q in (2,5,20,60):
    print(f"   mag={q}: {nm(0x0a,q)!r}")
