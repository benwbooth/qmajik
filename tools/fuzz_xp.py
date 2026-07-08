import sys, os, importlib.util
sys.path.insert(0, os.path.join(os.environ["ROOT"], "tools"))
spec=importlib.util.spec_from_file_location("xp", os.path.join(os.environ["ROOT"],"tools/oracle_xp_check.py"))
xp=importlib.util.module_from_spec(spec)
try: spec.loader.exec_module(xp)
except SystemExit: pass
st=0x7a1
def rnd(lo,hi):
    global st; st=(st*1103515245+12345)&0xFFFFFFFF; return lo+st%(hi-lo+1)
m=mm=0; ex=[]
for _ in range(150):
    award=rnd(0,0xffff); start=rnd(0,0xffff)
    try: got=xp.run(award,start)
    except Exception: continue
    want=(start+award)&0xFFFFFFFF
    if got==want: m+=1
    else:
        mm+=1
        if len(ex)<6: ex.append((award,start,got,want))
print(f"xp award 0x10ECB fuzz: {m} match, {mm} mismatch")
if ex: print("mismatches (award,start,got,want):",ex)
