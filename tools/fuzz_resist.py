import sys, os, importlib.util
sys.path.insert(0, os.path.join(os.environ["ROOT"], "tools"))
spec=importlib.util.spec_from_file_location("rh", os.path.join(os.environ["ROOT"],"tools/oracle_resist_helper_check.py"))
try: rh=importlib.util.module_from_spec(spec); spec.loader.exec_module(rh)
except SystemExit: pass
st=0x1d1d
def rnd(lo,hi):
    global st; st=(st*1103515245+12345)&0xFFFFFFFF; return lo+st%(hi-lo+1)
m=mm=0; ex=[]
for _ in range(150):
    mag=rnd(0,300)
    try: ax=rh.run(mag, True)
    except Exception: continue
    if ax==min(100,mag): m+=1
    else:
        mm+=1
        if len(ex)<6: ex.append((mag,ax))
# with no child -> 0
try: ax0=rh.run(0, False)
except Exception: ax0=None
print(f"resist-scorer 2bd6:14fc fuzz: {m} match (AX==sum), {mm} mismatch; no-child AX={ax0}")
if ex: print("mismatches (mag,ax):",ex)
