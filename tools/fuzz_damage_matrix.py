import sys, os
sys.path.insert(0, os.path.join(os.environ["ROOT"], "tools"))
from emu_oracle import Oracle
ATT=0x62000; ATT_BODY=0x62800; DEF=0x63000; DEF_BODY=0x63800; SEED_FLAT=0x53400
STUBS=[(0x3625,0x1249),(0x1bbc,0x1498),(0x1bbc,0x14ca),(0x074e,0x030b),
       (0x074e,0x061e),(0x3fde,0x000f),(0x3874,0x000a)]
def floor3(v): return v if v>3 else 3
def predict(attack,phys,absorb,hp):
    strength=max(0,(floor3(phys)-18)//2)
    damage=strength+attack  # RAW attack (port behavior), not floor3
    pct=min(90,floor3(0)*3); pct=min(90,pct+floor3(absorb))
    return hp-(damage-damage*pct//100)
def run(attack,phys,prot,hp):
    orc=Oracle()
    for seg,off in STUBS: orc.stub_far(seg,off,lambda o:None)
    for b in (ATT,DEF,ATT_BODY,DEF_BODY): orc.zero(b,0x80)
    orc.w16(ATT+0x14,ATT_BODY&0xF); orc.w16(ATT+0x16,ATT_BODY>>4)
    orc.w16(DEF+0x14,DEF_BODY&0xF); orc.w16(DEF+0x16,DEF_BODY>>4)
    orc.w8(ATT_BODY+0xd,attack); orc.w8(ATT_BODY+0x6,phys)
    orc.w16(DEF_BODY+0x10,hp); orc.w8(DEF_BODY+0x1b,prot)
    orc.w16(0x40570+0x143,0x1111); orc.w16(0x40570+0x145,0x1111)
    orc.w16(SEED_FLAT,0x1234); orc.w16(SEED_FLAT+2,0)
    orc.call_far(0x34693,[ATT&0xF,ATT>>4,DEF&0xF,DEF>>4])
    return orc.r16(DEF_BODY+0x10)
st=0x12345
def rnd(lo,hi):
    global st; st=(st*1103515245+12345)&0xFFFFFFFF; return lo+st%(hi-lo+1)
m=mm=0; ex=[]
for _ in range(500):
    a,p,pr=rnd(0,90),rnd(0,60),rnd(0,90)
    hp=rnd(200,500)  # high enough to survive max damage (~111)
    try: o=run(a,p,pr,hp)&0xFFFF
    except Exception: continue
    e=predict(a,p,pr,hp)&0xFFFF
    if o==e: m+=1
    else:
        mm+=1
        if len(ex)<5: ex.append((a,p,pr,hp,o,e))
print(f"connected-hit damage 0x34693: {m} match, {mm} mismatch")
if ex: print("mismatches:",ex)
