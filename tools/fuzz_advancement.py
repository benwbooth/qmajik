import sys, os, importlib.util
sys.path.insert(0, os.path.join(os.environ["ROOT"], "tools"))
spec=importlib.util.spec_from_file_location("adv", os.path.join(os.environ["ROOT"],"tools/oracle_advancement_check.py"))
adv=importlib.util.module_from_spec(spec)
try: spec.loader.exec_module(adv)
except SystemExit: pass
st=0xadd
def rnd(lo,hi):
    global st; st=(st*1103515245+12345)&0xFFFFFFFF; return lo+st%(hi-lo+1)
m=mm=0; ex=[]
for _ in range(220):
    arch=rnd(0,21); power=rnd(1,25)
    thr=adv.ported_threshold(arch,power)
    # test xp just below and just at/above the threshold
    for xp in (max(0,thr-1), thr, thr+rnd(0,1000)):
        try: got=adv.run(arch,power,xp)
        except Exception: continue
        want=power
        while want<0x1e and xp>=adv.ported_threshold(arch,want):
            want+=1
        if got==want: m+=1
        else:
            mm+=1
            if len(ex)<6: ex.append((arch,power,hex(xp),hex(thr),got,want))
print(f"advancement 0x10BA4 fuzz: {m} match, {mm} mismatch")
if ex: print("mismatches (arch,power,xp,thr,got,want):",ex)
