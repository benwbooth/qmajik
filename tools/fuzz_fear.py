import sys, os, importlib.util
sys.path.insert(0, os.path.join(os.environ["ROOT"], "tools"))
spec=importlib.util.spec_from_file_location("fear", os.path.join(os.environ["ROOT"],"tools/oracle_fear_check.py"))
f=importlib.util.module_from_spec(spec); spec.loader.exec_module(f)
st=0xace
def rnd(lo,hi):
    global st; st=(st*1103515245+12345)&0xFFFFFFFF; return lo+st%(hi-lo+1)
m=mm=0; ex=[]
for _ in range(200):
    seed=rnd(1,0xffff); mag=rnd(0,60); power=rnd(0,99); courage=rnd(0,80)
    try: ax=f.run(seed,mag,power,courage)
    except Exception: continue
    s,raw=f.port_rand(seed); roll=raw%100+1
    expect=(roll+mag)<(courage+power)
    if (ax!=0)==expect: m+=1
    else:
        mm+=1
        if len(ex)<6: ex.append((seed,mag,power,courage,ax,expect))
print(f"fear 0x24B5D fuzz: {m} match, {mm} mismatch")
if ex: print("mismatches (seed,m,pw,cr,ax,expect):",ex)
