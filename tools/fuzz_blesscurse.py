import sys, os, importlib.util
sys.path.insert(0, os.path.join(os.environ["ROOT"], "tools"))
spec=importlib.util.spec_from_file_location("cb", os.path.join(os.environ["ROOT"],"tools/oracle_cure_bless_check.py"))
cb=importlib.util.module_from_spec(spec)
try: spec.loader.exec_module(cb)
except SystemExit: pass
from emu_oracle import Oracle
st=0xb1e5
def rnd(lo,hi):
    global st; st=(st*1103515245+12345)&0xFFFFFFFF; return lo+st%(hi-lo+1)
m=mm=0; ex=[]
for _ in range(120):
    mag=rnd(1,80)
    for flat,kind,sign,name in ((0x221E3,0x06,1,"bless"),(0x22631,0x07,-1,"curse")):
        orc=Oracle(); ctx=cb.Ctx()
        cb.setup(orc,ctx,mag,kind)
        try: orc.call_far(flat,[cb.VIC&0xF,cb.VIC>>4,cb.TRIG&0xF,cb.TRIG>>4],cs=0x21b3)
        except Exception: continue
        fa=[a for c in ctx.creates for a in c]
        w1=(sign*(mag//(4 if sign>0 else 5)+1))&0xFFFF; w2=(sign*mag)&0xFFFF
        if w1 in fa and w2 in fa: m+=1
        else:
            mm+=1
            if len(ex)<5: ex.append((name,mag,w1,w2,ctx.creates))
print(f"bless/curse fuzz: {m} match, {mm} mismatch")
if ex: print("mismatches:",ex[:3])
